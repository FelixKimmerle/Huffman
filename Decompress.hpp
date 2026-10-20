#pragma once
#include <optional>
#include <string>
#include "Packet.hpp"

// Returns std::nullopt if the packet is not valid compressed data
std::optional<std::string> Decompress(const Packet &packet);
