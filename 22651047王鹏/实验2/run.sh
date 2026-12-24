#!/usr/bin/env bash
set -euo pipefail
project_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cmake_args=(-DCMAKE_BUILD_TYPE=Release)
# 优先使用本项目依赖，也可复用同一电脑上实验一的私有开发库。
for prefix in "$project_dir/.local-deps/usr" "$project_dir/../实验1/.local-deps/usr"; do
    if [[ -d "$prefix" ]]; then
        cmake_args+=("-DCMAKE_PREFIX_PATH=$prefix")
        break
    fi
done
cmake -S "$project_dir" -B "$project_dir/build" "${cmake_args[@]}"
cmake --build "$project_dir/build" --parallel
exec "$project_dir/build/solar_lab2" "$@"
