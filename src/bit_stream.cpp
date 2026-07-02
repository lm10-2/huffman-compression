#include "bit_stream.h"

#include <stdexcept>

// ═══════════════════════════════════════════════════════════════════════════
//  BitWriter — Serialized bit-packing into byte-aligned output stream
// ═══════════════════════════════════════════════════════════════════════════

BitWriter::BitWriter(std::ostream& output)
    : out(output), buffer(0), bitCount(0), bytesWritten(0) {}

BitWriter::~BitWriter() {
    if (bitCount > 0) {
        flush();
    }
}

void BitWriter::writeBit(bool bit) {
    // Pack bits MSB-first into the buffer byte
    if (bit) {
        buffer |= (1 << (7 - bitCount));
    }
    bitCount++;

    // Flush complete byte to output stream
    if (bitCount == 8) {
        out.put(static_cast<char>(buffer));
        bytesWritten++;
        buffer = 0;
        bitCount = 0;
    }
}

void BitWriter::writeBits(const std::vector<bool>& bits) {
    for (bool bit : bits) {
        writeBit(bit);
    }
}

void BitWriter::writeByte(unsigned char byte) {
    // Write 8 bits MSB-first
    for (int i = 7; i >= 0; i--) {
        writeBit((byte >> i) & 1);
    }
}

void BitWriter::writeUint32(uint32_t value) {
    // Little-endian byte order
    for (int i = 0; i < 4; i++) {
        writeByte(static_cast<unsigned char>((value >> (i * 8)) & 0xFF));
    }
}

void BitWriter::writeUint64(uint64_t value) {
    // Little-endian byte order
    for (int i = 0; i < 8; i++) {
        writeByte(static_cast<unsigned char>((value >> (i * 8)) & 0xFF));
    }
}

void BitWriter::flush() {
    if (bitCount > 0) {
        // Pad remaining bits with zeros and flush
        out.put(static_cast<char>(buffer));
        bytesWritten++;
        buffer = 0;
        bitCount = 0;
    }
    out.flush();
}

// ═══════════════════════════════════════════════════════════════════════════
//  BitReader — Stream reconstruction from packed byte input
// ═══════════════════════════════════════════════════════════════════════════

BitReader::BitReader(std::istream& input)
    : in(input), buffer(0), bitsRemaining(0) {}

bool BitReader::readBit() {
    // Refill buffer when empty
    if (bitsRemaining == 0) {
        int c = in.get();
        if (c == std::char_traits<char>::eof()) {
            throw std::runtime_error("BitReader: unexpected end of stream");
        }
        buffer = static_cast<unsigned char>(c);
        bitsRemaining = 8;
    }

    // Extract MSB-first
    bitsRemaining--;
    return (buffer >> bitsRemaining) & 1;
}

unsigned char BitReader::readByte() {
    unsigned char result = 0;
    for (int i = 7; i >= 0; i--) {
        if (readBit()) {
            result |= (1 << i);
        }
    }
    return result;
}

uint32_t BitReader::readUint32() {
    uint32_t value = 0;
    for (int i = 0; i < 4; i++) {
        value |= static_cast<uint32_t>(readByte()) << (i * 8);
    }
    return value;
}

uint64_t BitReader::readUint64() {
    uint64_t value = 0;
    for (int i = 0; i < 8; i++) {
        value |= static_cast<uint64_t>(readByte()) << (i * 8);
    }
    return value;
}

bool BitReader::hasMore() const {
    return bitsRemaining > 0 || in.peek() != std::char_traits<char>::eof();
}
