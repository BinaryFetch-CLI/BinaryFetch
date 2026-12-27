#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/.."
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --parallel
./build-linux/bin/Release/BinaryFetch
