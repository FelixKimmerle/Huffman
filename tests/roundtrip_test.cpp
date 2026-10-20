// Roundtrip tests: compress -> write file -> read file -> decompress -> compare.
// Prints the compressed size relative to the original for every case.
// Also checks that files written by older versions still decompress and that
// corrupted input is rejected without crashing.
// Optional argument: a directory whose source files are used as extra real-world inputs.
#include "Compress.hpp"
#include "Decompress.hpp"
#include "File.hpp"
#include "Packet.hpp"
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

struct TestCase
{
    std::string name;
    std::string data;
};

static std::optional<std::string> DecompressString(const std::string &compressed)
{
    std::optional<Packet> packet = Packet::FromString(compressed);
    if (!packet)
    {
        return std::nullopt;
    }
    return Decompress(*packet);
}

// "hello world hello huffman\n" compressed by the original implementation
static bool TestFormatCompatibility()
{
    const unsigned char legacy[] = {0x00, 0x05, 0x3b, 0xdd, 0xa6, 0x36, 0xd7, 0x64, 0x9b, 0x5c, 0x30,
                                    0xd5, 0x0b, 0x34, 0x10, 0xfb, 0x45, 0xa6, 0xcb, 0x81, 0xcf, 0x3f,
                                    0x99, 0x8b, 0x81, 0xc5, 0x8a, 0xad, 0xdf, 0x56, 0x00};
    std::string compressed(reinterpret_cast<const char *>(legacy), sizeof(legacy));
    std::optional<std::string> text = DecompressString(compressed);
    return text && *text == "hello world hello huffman\n";
}

// Truncated and bit-flipped data must not crash (run under ASan to be sure)
static bool TestCorruptInput(const std::vector<TestCase> &cases)
{
    std::mt19937 rng(1);
    for (const TestCase &tc : cases)
    {
        std::string compressed = Compress(tc.data).ToString();
        for (std::size_t len = 0; len < compressed.size() && len < 64; len++)
        {
            DecompressString(compressed.substr(0, len));
        }
        for (int i = 0; i < 64; i++)
        {
            std::string corrupt = compressed;
            corrupt[rng() % corrupt.size()] ^= static_cast<char>(1 << (rng() % 8));
            DecompressString(corrupt);
        }
    }
    std::string garbage(1000, '\0');
    for (int i = 0; i < 64; i++)
    {
        for (auto &c : garbage)
        {
            c = static_cast<char>(rng() & 0xFF);
        }
        garbage[0] = static_cast<char>(i % 8);
        DecompressString(garbage);
    }
    // Header claims more used bits than possible
    return !DecompressString(std::string("\x08\x00", 2)) && !DecompressString("") &&
           !DecompressString(std::string(1, '\0'));
}

static std::vector<TestCase> MakeCases(const std::string &sourceDir)
{
    std::vector<TestCase> cases;
    cases.push_back({"empty", ""});
    cases.push_back({"single byte", "a"});
    cases.push_back({"one symbol x1000", std::string(1000, 'z')});
    cases.push_back({"two symbols", "abababababbbbbbaaaaaaabab"});
    cases.push_back({"null bytes", std::string(64, '\0') + "x" + std::string(64, '\0')});

    std::string all;
    for (int i = 0; i < 256; i++)
    {
        all += (char)i;
    }
    cases.push_back({"all 256 bytes", all});

    std::string text;
    for (int i = 0; i < 200; i++)
    {
        text += "The quick brown fox jumps over the lazy dog. Huffman coding assigns short codes to frequent symbols.\n";
    }
    cases.push_back({"english text", text});

    std::mt19937 rng(42);
    std::string uniform(100000, '\0');
    for (auto &c : uniform)
    {
        c = (char)(rng() & 0xFF);
    }
    cases.push_back({"random uniform", uniform});

    std::geometric_distribution<int> geo(0.3);
    std::string skewed(100000, '\0');
    for (auto &c : skewed)
    {
        c = (char)('a' + geo(rng) % 26);
    }
    cases.push_back({"random skewed", skewed});

    if (!sourceDir.empty())
    {
        for (const char *f : {"Compress.cpp", "Packet.cpp", "README.md"})
        {
            if (std::optional<std::string> content = ReadFile(sourceDir + "/" + f))
            {
                cases.push_back({f, *content});
            }
        }
    }
    return cases;
}

int main(int argc, char **argv)
{
    std::string sourceDir = argc > 1 ? argv[1] : "";
    const std::string tmpFile = "roundtrip_test.huf";
    int failures = 0;

    std::cout << std::left << std::setw(20) << "case" << std::right
              << std::setw(10) << "original" << std::setw(12) << "compressed"
              << std::setw(10) << "ratio" << "  result" << std::endl;

    std::vector<TestCase> cases = MakeCases(sourceDir);
    for (const TestCase &tc : cases)
    {
        std::string compressed = Compress(tc.data).ToString();
        bool ok = WriteFile(tmpFile, compressed);

        std::optional<std::string> fromFile = ReadFile(tmpFile);
        std::optional<std::string> restored = fromFile ? DecompressString(*fromFile) : std::nullopt;
        ok = ok && restored && *restored == tc.data;
        if (!ok)
        {
            failures++;
        }

        std::cout << std::left << std::setw(20) << tc.name << std::right
                  << std::setw(10) << tc.data.size() << std::setw(12) << compressed.size();
        if (tc.data.empty())
        {
            std::cout << std::setw(10) << "-";
        }
        else
        {
            double ratio = 100.0 * compressed.size() / tc.data.size();
            std::cout << std::setw(9) << std::fixed << std::setprecision(1) << ratio << "%";
        }
        std::cout << "  " << (ok ? "OK" : "FAIL") << std::endl;
    }
    std::remove(tmpFile.c_str());

    bool compatible = TestFormatCompatibility();
    std::cout << "legacy file format: " << (compatible ? "OK" : "FAIL") << std::endl;
    bool corrupt = TestCorruptInput(cases);
    std::cout << "corrupt input rejected: " << (corrupt ? "OK" : "FAIL") << std::endl;
    failures += !compatible + !corrupt;

    if (failures > 0)
    {
        std::cout << failures << " test(s) failed" << std::endl;
        return 1;
    }
    std::cout << "All tests passed" << std::endl;
    return 0;
}
