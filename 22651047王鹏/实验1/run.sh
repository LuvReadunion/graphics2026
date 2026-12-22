#!/usr/bin/env bash
set -euo pipefail

project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cmake_args=(-DCMAKE_BUILD_TYPE=Debug)

# 本机没有 sudo 免密权限，开发依赖已解压到项目私有目录。
# 在其他机器安装系统依赖后，不需要这个目录。
if [[ -d "$project_dir/.local-deps/usr" ]]; then
    cmake_args+=("-DCMAKE_PREFIX_PATH=$project_dir/.local-deps/usr")
fi

cmake -S "$project_dir" -B "$project_dir/build" "${cmake_args[@]}"
cmake --build "$project_dir/build" --parallel
exec "$project_dir/build/opengl_lab1"
