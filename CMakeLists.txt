cmake_minimum_required(VERSION 3.14)
project(Huffman LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(huffman_core STATIC
    Compress.cpp
    Decompress.cpp
    File.cpp
    Packet.cpp
)
target_include_directories(huffman_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(MSVC)
    target_compile_options(huffman_core PUBLIC /W4)
else()
    target_compile_options(huffman_core PUBLIC -Wall -Wextra)
endif()

add_executable(Huffman main.cpp InputParser.cpp)
target_link_libraries(Huffman PRIVATE huffman_core)

option(HUFFMAN_BUILD_TESTS "Build the roundtrip tests" ON)
if(HUFFMAN_BUILD_TESTS)
    enable_testing()
    add_executable(roundtrip_test tests/roundtrip_test.cpp)
    target_link_libraries(roundtrip_test PRIVATE huffman_core)
    add_test(NAME roundtrip
             COMMAND roundtrip_test ${CMAKE_CURRENT_SOURCE_DIR}
             WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
endif()
