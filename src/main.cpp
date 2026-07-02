#include "compression_engine.h"
#include "frequency_analyzer.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
// Portable file utilities (no <filesystem> dependency for GCC < 8)
// ─────────────────────────────────────────────────────────────────────────────
static bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

static bool removeFile(const std::string& path) {
    return std::remove(path.c_str()) == 0;
}

static std::string getExtension(const std::string& path) {
    auto dot = path.rfind('.');
    if (dot == std::string::npos) return "";
    return path.substr(dot);
}

static std::string removeExtension(const std::string& path) {
    auto dot = path.rfind('.');
    if (dot == std::string::npos) return path;
    return path.substr(0, dot);
}

// ─────────────────────────────────────────────────────────────────────────────
// Usage and help text
// ─────────────────────────────────────────────────────────────────────────────
static void printBanner() {
    std::cout << R"(
  ╔═══════════════════════════════════════════════════════╗
  ║   ██╗  ██╗██╗   ██╗███████╗███████╗                  ║
  ║   ██║  ██║██║   ██║██╔════╝██╔════╝                  ║
  ║   ███████║██║   ██║█████╗  █████╗                    ║
  ║   ██╔══██║██║   ██║██╔══╝  ██╔══╝                    ║
  ║   ██║  ██║╚██████╔╝██║     ██║                       ║
  ║   ╚═╝  ╚═╝ ╚═════╝ ╚═╝     ╚═╝                       ║
  ║                                                       ║
  ║   Huffman File Compression Engine v1.0                ║
  ║   Lossless compression using optimal prefix codes     ║
  ╚═══════════════════════════════════════════════════════╝
)" << std::endl;
}

static void printUsage(const char* programName) {
    std::cout << "  Usage:\n";
    std::cout << "    " << programName << " compress   <input> [output]    Compress a file\n";
    std::cout << "    " << programName << " decompress <input> [output]    Decompress a .huff file\n";
    std::cout << "    " << programName << " analyze    <input>             Analyze file statistics\n";
    std::cout << "    " << programName << " --help                         Show this help message\n";
    std::cout << "\n";
    std::cout << "  If [output] is omitted:\n";
    std::cout << "    compress:   <input>.huff\n";
    std::cout << "    decompress: removes .huff extension (or appends .out)\n";
    std::cout << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// Derive default output path
// ─────────────────────────────────────────────────────────────────────────────
static std::string defaultCompressOutput(const std::string& input) {
    return input + ".huff";
}

static std::string defaultDecompressOutput(const std::string& input) {
    if (getExtension(input) == ".huff") {
        return removeExtension(input);
    }
    return input + ".out";
}

// ─────────────────────────────────────────────────────────────────────────────
// Verify file integrity by comparing original and decompressed files
// ─────────────────────────────────────────────────────────────────────────────
static bool verifyFiles(const std::string& file1, const std::string& file2) {
    std::ifstream f1(file1, std::ios::binary);
    std::ifstream f2(file2, std::ios::binary);

    if (!f1.is_open() || !f2.is_open()) return false;

    // Compare sizes
    f1.seekg(0, std::ios::end);
    f2.seekg(0, std::ios::end);
    if (f1.tellg() != f2.tellg()) return false;

    // Compare contents
    f1.seekg(0);
    f2.seekg(0);

    constexpr size_t CHUNK = 8192;
    char buf1[CHUNK], buf2[CHUNK];
    while (f1.good() && f2.good()) {
        f1.read(buf1, CHUNK);
        f2.read(buf2, CHUNK);
        auto count1 = f1.gcount();
        auto count2 = f2.gcount();
        if (count1 != count2) return false;
        if (std::memcmp(buf1, buf2, static_cast<size_t>(count1)) != 0) return false;
    }

    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
// Main entry point
// ─────────────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        printBanner();
        printUsage(argc > 0 ? argv[0] : "huffman");
        return 0;
    }

    std::string command = argv[1];
    CompressionEngine engine;

    try {
        // ── COMPRESS ─────────────────────────────────────────────────────
        if (command == "compress") {
            if (argc < 3) {
                std::cerr << "  Error: missing input file.\n";
                printUsage(argv[0]);
                return 1;
            }

            std::string inputPath = argv[2];
            std::string outputPath = (argc >= 4)
                ? argv[3]
                : defaultCompressOutput(inputPath);

            if (!fileExists(inputPath)) {
                std::cerr << "  Error: file not found: " << inputPath << "\n";
                return 1;
            }

            printBanner();
            std::cout << "  Compressing: " << inputPath << "\n";
            std::cout << "  Output:      " << outputPath << "\n\n";

            CompressionStats stats = engine.compress(inputPath, outputPath);
            CompressionEngine::printStats(stats, true);

            // ── Roundtrip verification ───────────────────────────────────
            std::cout << "  Verifying integrity (roundtrip decompress)...\n";
            std::string verifyPath = outputPath + ".verify_tmp";
            try {
                engine.decompress(outputPath, verifyPath);
                if (verifyFiles(inputPath, verifyPath)) {
                    std::cout << "  [OK] Integrity verified: zero data loss confirmed.\n\n";
                } else {
                    std::cerr << "  [FAIL] WARNING: integrity check failed!\n\n";
                }
                removeFile(verifyPath);
            } catch (...) {
                std::cerr << "  [FAIL] WARNING: integrity verification failed.\n\n";
                removeFile(verifyPath);
            }
        }
        // ── DECOMPRESS ───────────────────────────────────────────────────
        else if (command == "decompress") {
            if (argc < 3) {
                std::cerr << "  Error: missing input file.\n";
                printUsage(argv[0]);
                return 1;
            }

            std::string inputPath = argv[2];
            std::string outputPath = (argc >= 4)
                ? argv[3]
                : defaultDecompressOutput(inputPath);

            if (!fileExists(inputPath)) {
                std::cerr << "  Error: file not found: " << inputPath << "\n";
                return 1;
            }

            printBanner();
            std::cout << "  Decompressing: " << inputPath << "\n";
            std::cout << "  Output:        " << outputPath << "\n\n";

            CompressionStats stats = engine.decompress(inputPath, outputPath);
            CompressionEngine::printStats(stats, false);

            std::cout << "  [OK] File decompressed successfully.\n\n";
        }
        // ── ANALYZE ──────────────────────────────────────────────────────
        else if (command == "analyze") {
            if (argc < 3) {
                std::cerr << "  Error: missing input file.\n";
                printUsage(argv[0]);
                return 1;
            }

            std::string inputPath = argv[2];

            if (!fileExists(inputPath)) {
                std::cerr << "  Error: file not found: " << inputPath << "\n";
                return 1;
            }

            printBanner();
            std::cout << "  Analyzing: " << inputPath << "\n";

            FrequencyData data = FrequencyAnalyzer::analyze(inputPath);
            FrequencyAnalyzer::printDistribution(data);

            // Show estimated compression
            if (data.totalBytes > 0) {
                double estimatedCompressed = (data.shannonEntropy * data.totalBytes) / 8.0;
                double estimatedRatio = estimatedCompressed / static_cast<double>(data.totalBytes);
                std::cout << "  Estimated compression ratio: "
                          << std::fixed << std::setprecision(1)
                          << (estimatedRatio * 100.0) << "%\n";
                std::cout << "  Estimated space savings:     "
                          << std::fixed << std::setprecision(1)
                          << ((1.0 - estimatedRatio) * 100.0) << "%\n\n";
            }
        }
        else {
            std::cerr << "  Error: unknown command '" << command << "'\n";
            printUsage(argv[0]);
            return 1;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "\n  Error: " << e.what() << "\n\n";
        return 1;
    }

    return 0;
}
