#!/bin/sh
# Builds TECTON on macOS and Linux and runs the core tests.
set -e
cd "$(dirname "$0")/.."
cmake -B build -DCMAKE_BUILD_TYPE=Release "$@"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure -E "plugin|everyparameter"
echo "Done: build/TECTON_artefacts/Release"
