cmake_minimum_required(VERSION 3.16)
project(HuffmanCompression VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Main executable
add_executable(huffman
    src/main.cpp
    src/frequency_analyzer.cpp
    src/huffman_tree.cpp
    src/bit_stream.cpp
    src/compression_engine.cpp
)

target_include_directories(huffman PRIVATE include)

# Platform-specific optimizations
if(MSVC)
    target_compile_options(huffman PRIVATE /W4 /O2)
else()
    target_compile_options(huffman PRIVATE -Wall -Wextra -O2)
endif()
