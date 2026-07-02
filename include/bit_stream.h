#pragma once

#include <cstdint>
#include <iostream>
#include <vector>

/**
 * @brief Bitwise output stream that performs serialized bit-packing into bytes.
 *        Accumulates individual bits in an internal buffer and flushes complete
 *        bytes to the underlying output stream. MSB-first bit ordering.
 */
class BitWriter {
public:
    explicit BitWriter(std::ostream& output);
    ~BitWriter();

    /// Write a single bit (MSB-first packing)
    void writeBit(bool bit);

    /// Write a sequence of bits
    void writeBits(const std::vector<bool>& bits);

    /// Write a full byte (8 bits, MSB first)
    void writeByte(unsigned char byte);

    /// Write a 32-bit unsigned integer (little-endian byte order)
    void writeUint32(uint32_t value);

    /// Write a 64-bit unsigned integer (little-endian byte order)
    void writeUint64(uint64_t value);

    /// Flush any remaining buffered bits (padded with zeros)
    void flush();

    uint64_t getBytesWritten() const { return bytesWritten; }

private:
    std::ostream& out;
    unsigned char buffer;
    int bitCount;
    uint64_t bytesWritten;
};

/**
 * @brief Bitwise input stream that performs stream reconstruction from packed bytes.
 *        Reads bytes on demand and extracts individual bits. MSB-first ordering.
 */
class BitReader {
public:
    explicit BitReader(std::istream& input);

    /// Read a single bit
    bool readBit();

    /// Read a full byte (8 bits, MSB first)
    unsigned char readByte();

    /// Read a 32-bit unsigned integer (little-endian byte order)
    uint32_t readUint32();

    /// Read a 64-bit unsigned integer (little-endian byte order)
    uint64_t readUint64();

    /// Check if there is more data available
    bool hasMore() const;

private:
    std::istream& in;
    unsigned char buffer;
    int bitsRemaining;
};
