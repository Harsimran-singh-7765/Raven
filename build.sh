#!/usr/bin/env bash
# ============================================================
#  RAVEN Build Script (Linux / WSL / macOS)
# ============================================================
set -e

BUILD_TYPE="${1:-Release}"

if [ "$1" = "clean" ]; then
    echo "[RAVEN] Cleaning build/"
    rm -rf build/
    exit 0
fi

echo "[RAVEN] Building ($BUILD_TYPE)..."
mkdir -p build
cd build
cmake .. -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
cmake --build . --parallel "$(nproc)"
cd ..

echo ""
echo "[RAVEN] Binaries are in: build/bin/"
echo "  Run unit & integration tests:"
echo "    ./build/bin/raven_tests"
echo ""
echo "  Run security demo:"
echo "    ./build/bin/raven_security_demo"
echo ""
echo "  Run cluster:"
echo "    ./build/bin/raven_server &"
echo "    ./build/bin/raven_worker worker-1 localhost &"
echo "    ./build/bin/raven_client submit localhost 7777 ECHO 'hello RAVEN'"
