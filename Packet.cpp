#include "Packet.hpp"

unsigned char Packet::GetByte(std::size_t index) const
{
    unsigned char output = 0;
    for (int i = 0; i < 8; i++)
    {
        if (GetBit(index + i))
        {
            output |= 1 << i;
        }
    }
    return output;
}

std::string Packet::ToString() const
{
    char usedBits = static_cast<char>(bitCount % 8);
    std::string str(1, usedBits);
    str += data;
    if (usedBits == 0)
    {
        str.push_back(0);
    }
    return str;
}

std::optional<Packet> Packet::FromString(const std::string &str)
{
    // Header byte plus at least the (possibly padding only) last data byte
    if (str.size() < 2)
    {
        return std::nullopt;
    }
    unsigned char usedBits = str[0];
    if (usedBits >= 8)
    {
        return std::nullopt;
    }
    Packet packet;
    packet.data = str.substr(1);
    if (usedBits == 0)
    {
        packet.data.pop_back();
    }
    packet.bitCount = packet.data.size() * 8 - (usedBits == 0 ? 0 : 8 - usedBits);
    return packet;
}
