#pragma once

#include <cstdint>
#include <string>

/**
 * @brief Measurable compression ratio analytics and information-theoretic metrics.
 */
struct CompressionStats {
    uint64_t originalSize    = 0;
    uint64_t compressedSize  = 0;
    double compressionRatio  = 0.0;  // compressed / original
    double spaceSavings      = 0.0;  // 1.0 - compressionRatio
    double shannonEntropy    = 0.0;  // bits per symbol
    double averageCodeLength = 0.0;  // bits per symbol
    double theoreticalMin    = 0.0;  // bytes (entropy * totalBytes / 8)
    int uniqueSymbols        = 0;
};

/**
 * @brief Lossless file compression engine using Huffman coding.
 *
 * Compressed file format:
 *   [4 bytes]    Magic number: "HUFF"
 *   [1 byte]     Format version
 *   [8 bytes]    Original file size (uint64_t, little-endian)
 *   [variable]   Serialized Huffman tree (pre-order, bit-packed)
 *   [variable]   Compressed data (bit-packed Huffman codewords)
 *   [0-7 bits]   Padding to byte boundary
 */
class CompressionEngine {
public:
    static constexpr unsigned char MAGIC[4] = {'H', 'U', 'F', 'F'};
    static constexpr uint8_t FORMAT_VERSION = 1;

    /**
     * @brief Compress a file using Huffman coding with greedy min-heap
     *        tree construction and bitwise encoding.
     * @return Compression statistics including ratio and entropy metrics.
     */
    CompressionStats compress(const std::string& inputPath,
                              const std::string& outputPath);

    /**
     * @brief Decompress a Huffman-encoded file, reconstructing the original
     *        data with zero data loss using the embedded tree header.
     * @return Decompression statistics.
     */
    CompressionStats decompress(const std::string& inputPath,
                                const std::string& outputPath);

    /// Print formatted compression/decompression statistics to stdout
    static void printStats(const CompressionStats& stats, bool isCompression = true);
};
