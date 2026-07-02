#pragma once

#include <cstdint>
#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <vector>

// Forward declarations
class BitWriter;
class BitReader;

/**
 * @brief Node in the Huffman binary trie. Leaf nodes store a byte value;
 *        internal nodes connect two subtrees with combined frequency.
 */
struct HuffmanNode {
    unsigned char byte;
    uint64_t frequency;
    std::shared_ptr<HuffmanNode> left;
    std::shared_ptr<HuffmanNode> right;
    bool isLeaf;

    /// Construct a leaf node
    HuffmanNode(unsigned char b, uint64_t f)
        : byte(b), frequency(f), left(nullptr), right(nullptr), isLeaf(true) {}

    /// Construct an internal node
    HuffmanNode(uint64_t f, std::shared_ptr<HuffmanNode> l, std::shared_ptr<HuffmanNode> r)
        : byte(0), frequency(f), left(std::move(l)), right(std::move(r)), isLeaf(false) {}
};

/// Maps each byte value to its variable-length Huffman codeword
using CodeTable = std::unordered_map<unsigned char, std::vector<bool>>;

/**
 * @brief Huffman tree with greedy min-heap construction in O(n log n),
 *        binary trie traversal for prefix code generation, and
 *        pre-order serialization for self-contained file recovery.
 */
class HuffmanTree {
public:
    HuffmanTree() : root(nullptr) {}

    /**
     * @brief Build the Huffman tree from a frequency map using a min-heap
     *        priority queue (greedy algorithm, O(n log n) time complexity).
     */
    void build(const std::unordered_map<unsigned char, uint64_t>& frequencies);

    /**
     * @brief Traverse the binary trie to generate unique variable-length
     *        prefix codewords for each symbol.
     */
    CodeTable generateCodes() const;

    /**
     * @brief Compute the weighted average code length in bits per symbol.
     */
    double averageCodeLength(const std::unordered_map<unsigned char, uint64_t>& frequencies) const;

    /**
     * @brief Serialize the Huffman tree into the bit stream using pre-order
     *        traversal (1 + byte for leaves, 0 for internal nodes).
     */
    void serialize(BitWriter& writer) const;

    /**
     * @brief Deserialize a Huffman tree from the bit stream, reconstructing
     *        the full trie for decompression.
     */
    void deserialize(BitReader& reader);

    /**
     * @brief Decode a single byte by traversing the trie according to
     *        the encoded bit stream (left = 0, right = 1).
     */
    unsigned char decodeByte(BitReader& reader) const;

    bool isEmpty() const { return root == nullptr; }

private:
    std::shared_ptr<HuffmanNode> root;

    /// Comparator for min-heap priority queue (lowest frequency = highest priority)
    struct CompareNodes {
        bool operator()(const std::shared_ptr<HuffmanNode>& a,
                        const std::shared_ptr<HuffmanNode>& b) const {
            return a->frequency > b->frequency;
        }
    };

    void generateCodesHelper(const std::shared_ptr<HuffmanNode>& node,
                             std::vector<bool>& code, CodeTable& table) const;

    void serializeHelper(const std::shared_ptr<HuffmanNode>& node,
                         BitWriter& writer) const;

    std::shared_ptr<HuffmanNode> deserializeHelper(BitReader& reader);
};
