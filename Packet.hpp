#pragma once
#include <cstddef>
#include <optional>
#include <string>

// A growable sequence of bits, stored MSB first.
class Packet
{
  public:
    void Reserve(std::size_t bits) { data.reserve((bits + 7) / 8); }

    void AddBit(bool value)
    {
        if (bitCount % 8 == 0)
        {
            data.push_back(0);
        }
        if (value)
        {
            data.back() |= static_cast<char>(0x80 >> (bitCount % 8));
        }
        bitCount++;
    }

    bool GetBit(std::size_t index) const
    {
        return (static_cast<unsigned char>(data[index / 8]) >> (7 - index % 8)) & 1;
    }

    // Reads the 8 bits starting at index as a byte, least significant bit first
    unsigned char GetByte(std::size_t index) const;

    std::size_t GetSize() const { return bitCount; }

    // Serialized format: one byte with the number of used bits in the last
    // data byte (0 means the last byte is padding only), followed by the data.
    std::string ToString() const;
    static std::optional<Packet> FromString(const std::string &str);

  private:
    std::string data;
    std::size_t bitCount = 0;
};
