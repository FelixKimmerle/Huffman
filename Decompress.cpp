#include "Decompress.hpp"
#include "Node.hpp"

namespace
{
// With at most 256 leaves no valid tree is deeper than this. Limiting the
// depth also protects against stack overflows on malformed input.
constexpr int MaxDepth = 256;

std::unique_ptr<Node> ReadTree(const Packet &packet, std::size_t &pos, int depth)
{
    if (pos >= packet.GetSize() || depth > MaxDepth)
    {
        return nullptr;
    }
    auto node = std::make_unique<Node>();
    if (packet.GetBit(pos++))
    {
        if (pos + 8 > packet.GetSize())
        {
            return nullptr;
        }
        node->symbol = packet.GetByte(pos);
        pos += 8;
        return node;
    }
    node->right = ReadTree(packet, pos, depth + 1);
    node->left = node->right ? ReadTree(packet, pos, depth + 1) : nullptr;
    if (!node->left)
    {
        return nullptr;
    }
    return node;
}
} // namespace

std::optional<std::string> Decompress(const Packet &packet)
{
    if (packet.GetSize() == 0)
    {
        return std::string();
    }
    std::size_t pos = 0;
    std::unique_ptr<Node> root = ReadTree(packet, pos, 0);
    if (!root || root->IsLeaf())
    {
        return std::nullopt;
    }

    std::string output;
    const Node *node = root.get();
    for (std::size_t size = packet.GetSize(); pos < size; pos++)
    {
        node = packet.GetBit(pos) ? node->right.get() : node->left.get();
        if (node->IsLeaf())
        {
            output.push_back(static_cast<char>(node->symbol));
            node = root.get();
        }
    }
    // The data must end on a complete code
    if (node != root.get())
    {
        return std::nullopt;
    }
    return output;
}
