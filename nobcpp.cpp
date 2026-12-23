// Build script of Huffman (https://github.com/FelixKimmerle/nobcpp):
//
//     c++ -std=c++20 -o nobcpp nobcpp.cpp     once, it rebuilds itself afterwards
//     ./nobcpp release                        build build/release/Huffman
//     ./nobcpp run roundtrip_test -- .        the tests, with some source files as extra input
#include "nobcpp.hpp"

int main(int argc, char** argv)
{
    nob::rebuild_self(__FILE__, argc, argv, {"nobcpp.hpp"});

    nob::Build b(argc, argv);
    b.flags.std = 17;
    b.flags.warnings = nob::Warnings::Extra;

    auto core = b.static_lib("huffman_core");
    core->add_source("Compress.cpp").add_source("Decompress.cpp").add_source("File.cpp").add_source("Packet.cpp");
    core->include_dir(".");

    auto app = b.executable("Huffman");
    app->add_source("main.cpp").add_source("InputParser.cpp");
    app->link(core);

    auto tests = b.executable("roundtrip_test");
    tests->add_source("tests/roundtrip_test.cpp");
    tests->link(core);

    return b.run();
}
