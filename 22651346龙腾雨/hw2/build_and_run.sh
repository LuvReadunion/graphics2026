#!/usr/bin/env bash
set -euo pipefail

echo "======================================================"
echo "  太阳系 3D 模型 (OpenGL 3.3 Core) 编译与运行脚本"
echo "======================================================"

if ! command -v cmake >/dev/null 2>&1; then
    echo "[ERROR] 未检测到 cmake，请先安装 CMake（macOS: brew install cmake / Ubuntu: sudo apt install cmake）"
    exit 1
fi

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

echo "[OK] 编译成功，正在启动 SolarSystem3D ..."
./build/SolarSystem3D
