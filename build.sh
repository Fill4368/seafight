#!/usr/bin/env bash
set -e

PYBIND11_DIR=$(python3 -m pybind11 --cmakedir)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -Dpybind11_DIR="$PYBIND11_DIR"
cmake --build build -j
cp build/battleship_core*.so . 2>/dev/null || true
echo "Build complete!"
