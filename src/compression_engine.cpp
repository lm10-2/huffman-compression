#include "compression_engine.h"
#include "bit_stream.h"
#include "frequency_analyzer.h"
#include "huffman_tree.h"

// Out-of-line definitions for constexpr static members (required pre-C++17)
constexpr unsigned char CompressionEngine::MAGIC[4];
constexpr uint8_t CompressionEngine::FORMAT_VERSION;

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

// ─────────────────────────────────────────────────────────────────────────────
// Compress a file using Huffman coding
//
// Pipeline:
//   1. Read input -> frequency analysis (character distribution + entropy)
//   2. Build Huffman tree via greedy min-heap construction (O(n log n))
//   3. Generate variable-length prefix codes via binary trie traversal
//   4. Write header: magic + version + original size + serialized tree
//   5. Encode data: bitwise bit-packing of Huffman codewords
// ─────────────────────────────────────────────────────────────────────────────
CompressionStats CompressionEngine::compress(
    const std::string& inputPath,
    const std::string& outputPath)
{
    auto startTime = std::chrono::high_resolution_clock::now();

    // ── Step 1: Read input file ──────────────────────────────────────────
    std::ifstream inputFile(inputPath, std::ios::binary);
    if (!inputFile.is_open()) {
        throw std::runtime_error("Cannot open input file: " + inputPath);
    }

    std::vector<unsigned char> data(
        (std::istreambuf_iterator<char>(inputFile)),
        std::istreambuf_iterator<char>()
    );
    inputFile.close();

    CompressionStats stats;
    stats.originalSize = data.size();

    // ── Step 2: Frequency analysis ───────────────────────────────────────
    FrequencyData freqData = FrequencyAnalyzer::analyze(data);
    stats.shannonEntropy = freqData.shannonEntropy;
    stats.uniqueSymbols = freqData.uniqueSymbols;
    stats.theoreticalMin = (freqData.shannonEntropy * static_cast<double>(data.size())) / 8.0;

    // ── Open output file ─────────────────────────────────────────────────
    std::ofstream outputFile(outputPath, std::ios::binary);
    if (!outputFile.is_open()) {
        throw std::runtime_error("Cannot create output file: " + outputPath);
    }

    BitWriter writer(outputFile);

    // ── Step 3: Write header ─────────────────────────────────────────────
    // Magic number: "HUFF"
    for (int i = 0; i < 4; i++) {
        writer.writeByte(MAGIC[i]);
    }
    // Format version
    writer.writeByte(FORMAT_VERSION);
    // Original file size (64-bit, little-endian)
    writer.writeUint64(data.size());

    // ── Handle empty file edge case ──────────────────────────────────────
    if (data.empty()) {
        writer.flush();
        outputFile.close();
        stats.compressedSize = 13; // header only
        stats.compressionRatio = 0.0;
        stats.spaceSavings = 0.0;
        return stats;
    }

    // ── Step 4: Build Huffman tree (greedy min-heap, O(n log n)) ─────────
    HuffmanTree tree;
    tree.build(freqData.frequencies);

    // ── Step 5: Generate prefix codes (binary trie traversal) ────────────
    CodeTable codes = tree.generateCodes();
    stats.averageCodeLength = tree.averageCodeLength(freqData.frequencies);

    // ── Step 6: Serialize Huffman tree into header (pre-order) ───────────
    tree.serialize(writer);

    // ── Step 7: Encode data (bitwise bit-packing) ────────────────────────
    for (size_t i = 0; i < data.size(); i++) {
        const std::vector<bool>& code = codes.at(data[i]);
        writer.writeBits(code);
    }

    writer.flush();
    outputFile.close();

    // ── Compute compression analytics ────────────────────────────────────
    // Get actual compressed file size
    std::ifstream checkSize(outputPath, std::ios::binary | std::ios::ate);
    stats.compressedSize = static_cast<uint64_t>(checkSize.tellg());
    checkSize.close();

    if (stats.originalSize > 0) {
        stats.compressionRatio = static_cast<double>(stats.compressedSize)
                               / static_cast<double>(stats.originalSize);
        stats.spaceSavings = 1.0 - stats.compressionRatio;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

    std::cout << "  Compression completed in " << duration.count() << " ms\n";

    return stats;
}

// ─────────────────────────────────────────────────────────────────────────────
// Decompress a Huffman-encoded file
//
// Pipeline:
//   1. Read and validate header (magic + version)
//   2. Read original file size
//   3. Deserialize Huffman tree from embedded header
//   4. Decode data: trie traversal over bit stream -> reconstruct original bytes
// ─────────────────────────────────────────────────────────────────────────────
CompressionStats CompressionEngine::decompress(
    const std::string& inputPath,
    const std::string& outputPath)
{
    auto startTime = std::chrono::high_resolution_clock::now();

    // ── Open compressed file ─────────────────────────────────────────────
    std::ifstream inputFile(inputPath, std::ios::binary);
    if (!inputFile.is_open()) {
        throw std::runtime_error("Cannot open input file: " + inputPath);
    }

    // Get compressed file size
    inputFile.seekg(0, std::ios::end);
    uint64_t compressedSize = static_cast<uint64_t>(inputFile.tellg());
    inputFile.seekg(0, std::ios::beg);

    BitReader reader(inputFile);
    CompressionStats stats;
    stats.compressedSize = compressedSize;

    // ── Step 1: Validate magic number ────────────────────────────────────
    for (int i = 0; i < 4; i++) {
        unsigned char byte = reader.readByte();
        if (byte != MAGIC[i]) {
            throw std::runtime_error(
                "Invalid file format: missing HUFF magic number. "
                "This file was not compressed with this engine.");
        }
    }

    // ── Step 2: Validate version ─────────────────────────────────────────
    uint8_t version = reader.readByte();
    if (version != FORMAT_VERSION) {
        throw std::runtime_error(
            "Unsupported format version: " + std::to_string(version)
            + " (expected " + std::to_string(FORMAT_VERSION) + ")");
    }

    // ── Step 3: Read original file size ──────────────────────────────────
    uint64_t originalSize = reader.readUint64();
    stats.originalSize = originalSize;

    // ── Open output file ─────────────────────────────────────────────────
    std::ofstream outputFile(outputPath, std::ios::binary);
    if (!outputFile.is_open()) {
        throw std::runtime_error("Cannot create output file: " + outputPath);
    }

    // ── Handle empty file edge case ──────────────────────────────────────
    if (originalSize == 0) {
        outputFile.close();
        inputFile.close();
        stats.compressionRatio = 0.0;
        stats.spaceSavings = 0.0;
        return stats;
    }

    // ── Step 4: Deserialize Huffman tree from embedded header ─────────────
    HuffmanTree tree;
    tree.deserialize(reader);

    // ── Step 5: Decode data (trie traversal, zero data loss) ─────────────
    // We decode exactly originalSize bytes, using the original file size
    // stored in the header to know when to stop (ignoring padding bits).
    std::vector<unsigned char> outputBuffer;
    outputBuffer.reserve(static_cast<size_t>(originalSize));

    for (uint64_t i = 0; i < originalSize; i++) {
        unsigned char byte = tree.decodeByte(reader);
        outputBuffer.push_back(byte);
    }

    // Write decoded data to output
    outputFile.write(reinterpret_cast<const char*>(outputBuffer.data()),
                     static_cast<std::streamsize>(outputBuffer.size()));
    outputFile.close();
    inputFile.close();

    // ── Compute stats ────────────────────────────────────────────────────
    if (stats.originalSize > 0) {
        stats.compressionRatio = static_cast<double>(stats.compressedSize)
                               / static_cast<double>(stats.originalSize);
        stats.spaceSavings = 1.0 - stats.compressionRatio;
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);

    std::cout << "  Decompression completed in " << duration.count() << " ms\n";

    return stats;
}

// ─────────────────────────────────────────────────────────────────────────────
// Print formatted compression/decompression statistics
// ─────────────────────────────────────────────────────────────────────────────
void CompressionEngine::printStats(const CompressionStats& stats, bool isCompression) {
    std::string title = isCompression ? "Compression" : "Decompression";

    std::cout << "\n";
    std::cout << "  +===================================================+\n";
    std::cout << "  |     Huffman " << std::left << std::setw(15) << title << " Results          |\n";
    std::cout << "  +===================================================+\n";

    // Format sizes with comma separators
    auto formatSize = [](uint64_t size) -> std::string {
        std::string s = std::to_string(size);
        int insertPos = static_cast<int>(s.length()) - 3;
        while (insertPos > 0) {
            s.insert(insertPos, ",");
            insertPos -= 3;
        }
        return s;
    };

    std::cout << "  |  Original Size:    " << std::right << std::setw(15)
              << formatSize(stats.originalSize) << " bytes     |\n";
    std::cout << "  |  Compressed Size:  " << std::right << std::setw(15)
              << formatSize(stats.compressedSize) << " bytes     |\n";
    std::cout << "  +---------------------------------------------------+\n";
    std::cout << "  |  Compression Ratio:       " << std::right << std::setw(8)
              << std::fixed << std::setprecision(2) << (stats.compressionRatio * 100.0)
              << "%          |\n";
    std::cout << "  |  Space Savings:           " << std::right << std::setw(8)
              << std::fixed << std::setprecision(2) << (stats.spaceSavings * 100.0)
              << "%          |\n";

    if (isCompression) {
        std::cout << "  +---------------------------------------------------+\n";
        std::cout << "  |  Shannon Entropy:    " << std::right << std::setw(8)
                  << std::fixed << std::setprecision(4) << stats.shannonEntropy
                  << " bits/sym     |\n";
        std::cout << "  |  Avg Code Length:    " << std::right << std::setw(8)
                  << std::fixed << std::setprecision(4) << stats.averageCodeLength
                  << " bits/sym     |\n";
        std::cout << "  |  Unique Symbols:     " << std::right << std::setw(8)
                  << stats.uniqueSymbols << "               |\n";
        std::cout << "  |  Theoretical Min:    " << std::right << std::setw(11)
                  << std::fixed << std::setprecision(0) << stats.theoreticalMin
                  << " bytes       |\n";
    }

    std::cout << "  +===================================================+\n";
    std::cout << "\n";
}
