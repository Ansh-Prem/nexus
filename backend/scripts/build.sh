#!/usr/bin/env bash
set -e

cd "$(dirname "$0")/.."
mkdir -p build
cd build

cmake ..
cmake --build . -j
echo "[OK] Build complete. Run:"
echo "  ./nexus ../config/app.json"