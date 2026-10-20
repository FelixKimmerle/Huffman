#pragma once
#include <cstddef>
#include <memory>

struct Node
{
    unsigned char symbol = 0;
    std::size_t freq = 0;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;

    // Inner nodes always have both children
    bool IsLeaf() const { return left == nullptr; }
};
