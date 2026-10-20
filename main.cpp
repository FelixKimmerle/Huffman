#include <iostream>
#include "Compress.hpp"
#include "Decompress.hpp"
#include "File.hpp"
#include "InputParser.hpp"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char **argv)
{
    InputParser parser(argc, argv);
    bool help = parser.cmdOptionExists("-help") || parser.cmdOptionExists("-h") || parser.cmdOptionExists("--help");
    bool compress = parser.cmdOptionExists("-c");
    bool decompress = parser.cmdOptionExists("-d");
    if (help || compress == decompress)
    {
        std::cout << argv[0] << " (-d|-c) inputfile [-o outputfile]" << std::endl;
        std::cout << "-d Decompress" << std::endl;
        std::cout << "-c Compress" << std::endl;
        std::cout << "-o Output file (default: stdout)" << std::endl;
        return help ? 0 : 1;
    }

    std::string inputFile = parser.getCmdOption(compress ? "-c" : "-d");
    std::optional<std::string> input = ReadFile(inputFile);
    if (!input)
    {
        std::cerr << "Could not read input file '" << inputFile << "'" << std::endl;
        return 1;
    }

    std::string output;
    if (compress)
    {
        output = Compress(*input).ToString();
    }
    else
    {
        std::optional<Packet> packet = Packet::FromString(*input);
        std::optional<std::string> text;
        if (packet)
        {
            text = Decompress(*packet);
        }
        if (!text)
        {
            std::cerr << "'" << inputFile << "' is not a valid compressed file" << std::endl;
            return 1;
        }
        output = std::move(*text);
    }

    if (parser.cmdOptionExists("-o"))
    {
        std::string outputFile = parser.getCmdOption("-o");
        if (!WriteFile(outputFile, output))
        {
            std::cerr << "Could not write output file '" << outputFile << "'" << std::endl;
            return 1;
        }
    }
    else
    {
#ifdef _WIN32
        // Prevent newline translation of binary data
        _setmode(_fileno(stdout), _O_BINARY);
#endif
        std::cout.write(output.data(), output.size());
    }
    return 0;
}
