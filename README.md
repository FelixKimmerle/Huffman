# Huffman

A small, dependency-free file compressor in C++17 based on [Huffman coding](https://en.wikipedia.org/wiki/Huffman_coding).

## Building

The build system is [nobcpp](https://github.com/FelixKimmerle/nobcpp), a single header in this repository. You only need a C++20
compiler (the compressor itself is C++17).

```bash
c++ -std=c++20 -o nobcpp nobcpp.cpp   # once, it rebuilds itself afterwards
./nobcpp release                      # builds build/release/Huffman
```

Without `release` you get a debug build in `build/debug/`.

## Usage

```
Huffman (-c|-d) inputfile [-o outputfile]
  -c   Compress inputfile
  -d   Decompress inputfile
  -o   Write the result to outputfile (default: stdout)
```

Examples:

```bash
./build/release/Huffman -c notes.txt -o notes.huf
./build/release/Huffman -d notes.huf -o notes.txt
./build/release/Huffman -d notes.huf | less
```

## Tests

The roundtrip test compresses a set of inputs (empty input, single symbol, all 256 byte values, English text,
random data, some of the project's own source files), writes them to disk, decompresses them again and checks that
the result is identical to the original. For every case it prints the compressed size relative to the original.
It also checks that files written by earlier versions still decompress and that truncated or corrupted files are
rejected without crashing.

```bash
./nobcpp run roundtrip_test -- .
```

```
case                  original  compressed     ratio  result
empty                        0           2         -  OK
one symbol x1000          1000         129     12.9%  OK
english text             20200       11490     56.9%  OK
random uniform          100000      100321    100.3%  OK
random skewed           100000       37025     37.0%  OK
...
legacy file format: OK
corrupt input rejected: OK
All tests passed
```

## File format

| Bytes | Content |
|-------|---------|
| 1     | Number of used bits in the last data byte (0 means the last byte is padding only) |
| rest  | Bit stream, MSB first: the serialized Huffman tree followed by the encoded data |

The tree is stored in pre-order: `0` marks an inner node (followed by its right, then left subtree),
`1` marks a leaf and is followed by its 8-bit symbol (LSB first).
