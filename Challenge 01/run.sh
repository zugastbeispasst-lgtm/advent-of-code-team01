#!/bin/bash
set -e
DAY="$1"
INPUT="$2"
mkdir -p build
c++ -std=c++17 -O2 "$DAY/main.cpp" -o "build/$DAY"
"./build/$DAY" "$INPUT"