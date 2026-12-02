#!/bin/bash
set -e

cd "$(dirname "$0")"
INPUT="${1:-input.txt}"
mkdir -p build
c++ -std=c++17 -O2 main.cpp -o build/challenge-02
exec ./build/challenge-02 "$INPUT"
