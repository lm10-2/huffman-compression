# Huffman File Compression Engine

A lossless file compression engine built in **C++17** using Huffman coding, featuring greedy min-heap tree construction, binary encoding, and measurable compression ratio analytics.

## Features

- **Greedy Huffman Tree Construction** — Builds an optimal prefix-code tree using a min-heap priority queue in O(n log n) time
- **Binary Trie Traversal** — Generates unique variable-length codewords, achieving 40–60% compression on standard text files
- **Bitwise Encoding/Decoding** — Performs serialized bit-packing and stream reconstruction with zero data loss
- **Frequency Analysis Module** — Computes character distributions and Shannon entropy metrics across arbitrary input file types
- **Header Serialization Layer** — Embeds the Huffman tree into compressed output via pre-order traversal, enabling fully self-contained file recovery
- **Integrity Verification** — Automatic roundtrip verification confirms zero data loss after compression

## Architecture

```
┌─────────────────────────────────────────────────────────┐
│                  CompressionEngine                       │
│  Orchestrates the full compress/decompress pipeline      │
├─────────────────────┬───────────────────────────────────┤
│  FrequencyAnalyzer  │  HuffmanTree       │  BitStream   │
│  ─ byte counting    │  ─ min-heap build  │  ─ BitWriter │
│  ─ Shannon entropy  │  ─ code generation │  ─ BitReader │
│  ─ distribution     │  ─ serialization   │  ─ packing   │
└─────────────────────┴───────────────────────────────────┘
```

## Compressed File Format

| Offset   | Size     | Description                              |
|----------|----------|------------------------------------------|
| 0        | 4 bytes  | Magic number: `HUFF`                     |
| 4        | 1 byte   | Format version (currently `0x01`)        |
| 5        | 8 bytes  | Original file size (uint64, LE)          |
| 13       | variable | Serialized Huffman tree (bit-packed)     |
| variable | variable | Compressed data (Huffman codewords)      |
| end      | 0–7 bits | Zero-padding to byte boundary            |

## Building

Requires **CMake 3.16+** and a **C++17** compatible compiler.

```bash
# Create build directory
mkdir build && cd build

# Configure and build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

## Usage

```bash
# Compress a file
./huffman compress <input_file> [output_file]

# Decompress a .huff file
./huffman decompress <input_file.huff> [output_file]

# Analyze file statistics (entropy, frequency distribution)
./huffman analyze <input_file>
```

### Examples

```bash
# Compress a text file
./huffman compress novel.txt

# Decompress back to original
./huffman decompress novel.txt.huff novel_restored.txt

# Analyze character distribution and entropy
./huffman analyze dataset.csv
```

## Compression Analytics

The engine outputs detailed metrics after each operation:

```
  ╔═══════════════════════════════════════════════════╗
  ║     Huffman Compression     Results               ║
  ╠═══════════════════════════════════════════════════╣
  ║  Original Size:          123,456 bytes            ║
  ║  Compressed Size:         61,234 bytes            ║
  ╟───────────────────────────────────────────────────╢
  ║  Compression Ratio:        49.60%                 ║
  ║  Space Savings:            50.40%                 ║
  ╟───────────────────────────────────────────────────╢
  ║  Shannon Entropy:        4.5200 bits/sym          ║
  ║  Avg Code Length:        4.5800 bits/sym          ║
  ║  Unique Symbols:              95                  ║
  ║  Theoretical Min:         69,725 bytes            ║
  ╚═══════════════════════════════════════════════════╝
```

## Technical Details

### Time Complexity
- **Tree Construction**: O(n log n) — n unique symbols, priority queue operations
- **Code Generation**: O(n) — single DFS traversal of the tree
- **Encoding**: O(m) — m total bytes in input, constant-time code lookup
- **Decoding**: O(m · L) — m symbols, L average code length (tree traversal)

### Space Complexity
- **Frequency Table**: O(256) = O(1) — fixed alphabet size
- **Huffman Tree**: O(n) nodes — at most 511 nodes for byte alphabet
- **Code Table**: O(n · L) — n codes of average length L

## License

This project is provided for educational and portfolio purposes.
