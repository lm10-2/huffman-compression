#include "frequency_analyzer.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

// ─────────────────────────────────────────────────────────────────────────────
// Analyze frequency distribution from a file on disk
// ─────────────────────────────────────────────────────────────────────────────
FrequencyData FrequencyAnalyzer::analyze(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filePath);
    }

    // Read entire file into memory
    std::vector<unsigned char> data(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    file.close();

    return analyze(data);
}

// ─────────────────────────────────────────────────────────────────────────────
// Analyze frequency distribution from in-memory data
// ─────────────────────────────────────────────────────────────────────────────
FrequencyData FrequencyAnalyzer::analyze(const std::vector<unsigned char>& data) {
    FrequencyData result;
    result.totalBytes = data.size();

    if (data.empty()) {
        return result;
    }

    // Count frequency of each byte value (0-255)
    for (unsigned char byte : data) {
        result.frequencies[byte]++;
    }

    result.uniqueSymbols = static_cast<int>(result.frequencies.size());

    // Compute Shannon entropy
    result.shannonEntropy = computeEntropy(result.frequencies, result.totalBytes);

    // Build sorted distribution (descending by probability)
    result.distribution.reserve(result.frequencies.size());
    for (auto it = result.frequencies.begin(); it != result.frequencies.end(); ++it) {
        double probability = static_cast<double>(it->second) / static_cast<double>(result.totalBytes);
        result.distribution.emplace_back(it->first, probability);
    }
    std::sort(result.distribution.begin(), result.distribution.end(),
              [](const std::pair<unsigned char, double>& a,
                 const std::pair<unsigned char, double>& b) {
                  return a.second > b.second;
              });

    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Compute Shannon entropy: H = -Σ p(x) * log2(p(x))
// ─────────────────────────────────────────────────────────────────────────────
double FrequencyAnalyzer::computeEntropy(
    const std::unordered_map<unsigned char, uint64_t>& freq,
    uint64_t total)
{
    if (total == 0) return 0.0;

    double entropy = 0.0;
    for (auto it = freq.begin(); it != freq.end(); ++it) {
        if (it->second == 0) continue;
        double p = static_cast<double>(it->second) / static_cast<double>(total);
        entropy -= p * std::log2(p);
    }
    return entropy;
}

// ─────────────────────────────────────────────────────────────────────────────
// Print a formatted frequency distribution table
// ─────────────────────────────────────────────────────────────────────────────
void FrequencyAnalyzer::printDistribution(const FrequencyData& data, int maxRows) {
    std::cout << "\n";
    std::cout << "  +----------+--------------+------------+--------------------------+\n";
    std::cout << "  |  Symbol  |    Count     |  Prob (%)  |      Distribution        |\n";
    std::cout << "  +----------+--------------+------------+--------------------------+\n";

    int rows = std::min(maxRows, static_cast<int>(data.distribution.size()));

    for (int i = 0; i < rows; i++) {
        unsigned char byte = data.distribution[i].first;
        double prob = data.distribution[i].second;
        uint64_t count = data.frequencies.at(byte);

        // Format symbol as printable character or hex code
        std::string symbol;
        if (byte >= 33 && byte <= 126) {
            symbol = std::string("  '") + static_cast<char>(byte) + "'  ";
        } else if (byte == ' ') {
            symbol = " SPACE ";
        } else if (byte == '\n') {
            symbol = "  \\n   ";
        } else if (byte == '\r') {
            symbol = "  \\r   ";
        } else if (byte == '\t') {
            symbol = "  \\t   ";
        } else {
            char hex[8];
            std::snprintf(hex, sizeof(hex), " 0x%02X  ", byte);
            symbol = hex;
        }

        // Build histogram bar
        int barLen = static_cast<int>(prob * 80.0);
        if (barLen < 1 && count > 0) barLen = 1;
        if (barLen > 24) barLen = 24;
        std::string bar(barLen, '#');

        std::cout << "  | " << symbol << " | "
                  << std::setw(12) << count << " | "
                  << std::setw(8) << std::fixed << std::setprecision(2) << (prob * 100.0) << "% | "
                  << std::left << std::setw(24) << bar << std::right << " |\n";
    }

    if (static_cast<int>(data.distribution.size()) > maxRows) {
        int remaining = static_cast<int>(data.distribution.size()) - maxRows;
        std::cout << "  |  ...    |     ...      |    ...     | (+" << remaining
                  << " more symbols)        |\n";
    }

    std::cout << "  +----------+--------------+------------+--------------------------+\n";
    std::cout << "\n";
    std::cout << "  Total bytes:      " << data.totalBytes << "\n";
    std::cout << "  Unique symbols:   " << data.uniqueSymbols << "\n";
    std::cout << "  Shannon entropy:  " << std::fixed << std::setprecision(4)
              << data.shannonEntropy << " bits/symbol\n";
    std::cout << "  Theoretical min:  " << std::fixed << std::setprecision(1)
              << (data.shannonEntropy * data.totalBytes / 8.0) << " bytes\n";
    std::cout << "\n";
}
