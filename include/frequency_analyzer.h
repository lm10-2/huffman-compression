#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
#include <utility>

/**
 * @brief Encapsulates frequency analysis results including Shannon entropy
 *        and sorted character distributions for arbitrary input data.
 */
struct FrequencyData {
    std::unordered_map<unsigned char, uint64_t> frequencies;
    uint64_t totalBytes = 0;
    double shannonEntropy = 0.0;
    int uniqueSymbols = 0;
    std::vector<std::pair<unsigned char, double>> distribution; // sorted descending by frequency
};

/**
 * @brief Static utility class for computing character frequency distributions
 *        and information-theoretic entropy metrics across arbitrary file types.
 */
class FrequencyAnalyzer {
public:
    /// Analyze frequency distribution from a file on disk
    static FrequencyData analyze(const std::string& filePath);

    /// Analyze frequency distribution from in-memory data
    static FrequencyData analyze(const std::vector<unsigned char>& data);

    /// Compute Shannon entropy H = -Σ p(x) * log2(p(x)) in bits per symbol
    static double computeEntropy(const std::unordered_map<unsigned char, uint64_t>& freq,
                                 uint64_t total);

    /// Print a formatted frequency distribution table to stdout
    static void printDistribution(const FrequencyData& data, int maxRows = 20);
};
