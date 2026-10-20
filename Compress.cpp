#include "Compress.hpp"
#include "Node.hpp"
#include <algorithm>
#include <array>
#include <vector>

namespace
{
using Frequencies = std::array<std::size_t, 256>;
using Code = std::vector<bool>;
using CodeTable = std::array<Code, 256>;

std::unique_ptr<Node> CreateTree(const Frequencies &freq)
{
    std::vector<std::unique_ptr<Node>> heap;
    for (int symbol = 0; symbol < 256; symbol++)
    {
        if (freq[symbol] > 0)
        {
            auto leaf = std::make_unique<Node>();
            leaf->symbol = static_cast<unsigned char>(symbol);
            leaf->freq = freq[symbol];
            heap.push_back(std::move(leaf));
        }
    }
    if (heap.size() == 1)
    {
        // A tree with a single leaf would give that symbol an empty code.
        // Pair it with an unused dummy leaf so it gets a one-bit code.
        auto dummy = std::make_unique<Node>();
        dummy->symbol = static_cast<unsigned char>(heap.front()->symbol + 1);
        heap.push_back(std::move(dummy));
    }

    // Min-heap on frequency. std::priority_queue can't move elements out,
    // so the heap algorithms are used directly on the vector.
    auto greater = [](const std::unique_ptr<Node> &l, const std::unique_ptr<Node> &r) {
        return l->freq > r->freq;
    };
    auto popMin = [&]() {
        std::pop_heap(heap.begin(), heap.end(), greater);
        std::unique_ptr<Node> node = std::move(heap.back());
        heap.pop_back();
        return node;
    };
    std::make_heap(heap.begin(), heap.end(), greater);
    while (heap.size() > 1)
    {
        auto parent = std::make_unique<Node>();
        parent->left = popMin();
        parent->right = popMin();
        parent->freq = parent->left->freq + parent->right->freq;
        heap.push_back(std::move(parent));
        std::push_heap(heap.begin(), heap.end(), greater);
    }
    return std::move(heap.front());
}

// Left edges are 0, right edges are 1
void CreateCodes(const Node &node, Code &prefix, CodeTable &table)
{
    if (node.IsLeaf())
    {
        table[node.symbol] = prefix;
        return;
    }
    prefix.push_back(false);
    CreateCodes(*node.left, prefix, table);
    prefix.back() = true;
    CreateCodes(*node.right, prefix, table);
    prefix.pop_back();
}

// Pre-order: 0 for an inner node (right subtree first), 1 + 8 bit symbol for a leaf
void WriteTree(const Node &node, Packet &packet)
{
    if (node.IsLeaf())
    {
        packet.AddBit(true);
        for (int i = 0; i < 8; i++)
        {
            packet.AddBit((node.symbol >> i) & 1);
        }
        return;
    }
    packet.AddBit(false);
    WriteTree(*node.right, packet);
    WriteTree(*node.left, packet);
}
} // namespace

Packet Compress(const std::string &text)
{
    Packet packet;
    if (text.empty())
    {
        return packet;
    }

    Frequencies freq{};
    for (unsigned char c : text)
    {
        freq[c]++;
    }
    std::unique_ptr<Node> root = CreateTree(freq);
    CodeTable table;
    Code prefix;
    CreateCodes(*root, prefix, table);

    // The tree takes at most 10 bits per leaf
    std::size_t bits = 256 * 10;
    for (int symbol = 0; symbol < 256; symbol++)
    {
        bits += freq[symbol] * table[symbol].size();
    }
    packet.Reserve(bits);

    WriteTree(*root, packet);
    for (unsigned char c : text)
    {
        for (bool bit : table[c])
        {
            packet.AddBit(bit);
        }
    }
    return packet;
}
