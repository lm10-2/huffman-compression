#include "huffman_tree.h"
#include "bit_stream.h"

#include <stdexcept>

// ─────────────────────────────────────────────────────────────────────────────
// Build Huffman tree using a greedy min-heap priority queue — O(n log n)
// ─────────────────────────────────────────────────────────────────────────────
void HuffmanTree::build(const std::unordered_map<unsigned char, uint64_t>& frequencies) {
    if (frequencies.empty()) {
        root = nullptr;
        return;
    }

    // Create a min-heap priority queue of leaf nodes
    std::priority_queue<
        std::shared_ptr<HuffmanNode>,
        std::vector<std::shared_ptr<HuffmanNode>>,
        CompareNodes
    > minHeap;

    for (auto it = frequencies.begin(); it != frequencies.end(); ++it) {
        minHeap.push(std::make_shared<HuffmanNode>(it->first, it->second));
    }

    // Greedy algorithm: repeatedly merge the two lowest-frequency nodes
    // until a single tree remains. Each merge creates an internal node
    // whose frequency is the sum of its children.
    while (minHeap.size() > 1) {
        auto left = minHeap.top();  minHeap.pop();
        auto right = minHeap.top(); minHeap.pop();

        auto parent = std::make_shared<HuffmanNode>(
            left->frequency + right->frequency, left, right
        );
        minHeap.push(parent);
    }

    root = minHeap.top();
}

// ─────────────────────────────────────────────────────────────────────────────
// Generate prefix codes via binary trie traversal (DFS)
// Left edge = 0, Right edge = 1
// ─────────────────────────────────────────────────────────────────────────────
CodeTable HuffmanTree::generateCodes() const {
    CodeTable table;
    if (!root) return table;

    // Special case: single unique symbol (tree is a lone leaf)
    // Assign it the code {0} — a single-bit codeword
    if (root->isLeaf) {
        table[root->byte] = {false};
        return table;
    }

    std::vector<bool> code;
    generateCodesHelper(root, code, table);
    return table;
}

void HuffmanTree::generateCodesHelper(
    const std::shared_ptr<HuffmanNode>& node,
    std::vector<bool>& code,
    CodeTable& table) const
{
    if (!node) return;

    if (node->isLeaf) {
        table[node->byte] = code;
        return;
    }

    // Traverse left subtree (bit 0)
    code.push_back(false);
    generateCodesHelper(node->left, code, table);
    code.pop_back();

    // Traverse right subtree (bit 1)
    code.push_back(true);
    generateCodesHelper(node->right, code, table);
    code.pop_back();
}

// ─────────────────────────────────────────────────────────────────────────────
// Compute weighted average code length (bits per symbol)
// ─────────────────────────────────────────────────────────────────────────────
double HuffmanTree::averageCodeLength(
    const std::unordered_map<unsigned char, uint64_t>& frequencies) const
{
    CodeTable codes = generateCodes();
    if (codes.empty()) return 0.0;

    uint64_t totalFreq = 0;
    for (auto it = frequencies.begin(); it != frequencies.end(); ++it) {
        totalFreq += it->second;
    }
    if (totalFreq == 0) return 0.0;

    double weightedSum = 0.0;
    for (auto it = codes.begin(); it != codes.end(); ++it) {
        auto freqIt = frequencies.find(it->first);
        if (freqIt != frequencies.end()) {
            double probability = static_cast<double>(freqIt->second) / static_cast<double>(totalFreq);
            weightedSum += probability * static_cast<double>(it->second.size());
        }
    }

    return weightedSum;
}

// ─────────────────────────────────────────────────────────────────────────────
// Serialize the Huffman tree using pre-order traversal:
//   Leaf node:     1-bit (marker) + 8-bit (byte value)
//   Internal node: 0-bit (marker) + serialize(left) + serialize(right)
// This embeds the full tree structure into the compressed output for
// self-contained file recovery.
// ─────────────────────────────────────────────────────────────────────────────
void HuffmanTree::serialize(BitWriter& writer) const {
    if (!root) return;
    serializeHelper(root, writer);
}

void HuffmanTree::serializeHelper(
    const std::shared_ptr<HuffmanNode>& node,
    BitWriter& writer) const
{
    if (node->isLeaf) {
        writer.writeBit(true);          // 1 = leaf marker
        writer.writeByte(node->byte);   // 8-bit symbol value
    } else {
        writer.writeBit(false);         // 0 = internal node marker
        serializeHelper(node->left, writer);
        serializeHelper(node->right, writer);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Deserialize a Huffman tree from the bit stream (pre-order reconstruction)
// ─────────────────────────────────────────────────────────────────────────────
void HuffmanTree::deserialize(BitReader& reader) {
    root = deserializeHelper(reader);
}

std::shared_ptr<HuffmanNode> HuffmanTree::deserializeHelper(BitReader& reader) {
    bool isLeaf = reader.readBit();

    if (isLeaf) {
        unsigned char byte = reader.readByte();
        return std::make_shared<HuffmanNode>(byte, 0);
    } else {
        auto left = deserializeHelper(reader);
        auto right = deserializeHelper(reader);
        return std::make_shared<HuffmanNode>(0, left, right);
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Decode a single byte by walking the trie according to the bit stream:
//   0 -> left child, 1 -> right child, stop at leaf
// ─────────────────────────────────────────────────────────────────────────────
unsigned char HuffmanTree::decodeByte(BitReader& reader) const {
    if (!root) {
        throw std::runtime_error("Cannot decode: Huffman tree is empty");
    }

    // Special case: single-symbol tree (root is a leaf)
    if (root->isLeaf) {
        reader.readBit(); // consume the encoded 0-bit
        return root->byte;
    }

    auto node = root;
    while (!node->isLeaf) {
        bool bit = reader.readBit();
        node = bit ? node->right : node->left;

        if (!node) {
            throw std::runtime_error("Corrupted data: invalid Huffman code encountered");
        }
    }

    return node->byte;
}
