#!/bin/bash
# Builds the portable program in WSL (docs/portable_plan.md), from Windows:
#   wsl -d Ubuntu -u dev -- bash tools/wsl_build.sh [ninja arguments]
# The sources are copied to Linux's own disk first (only what changed): reading
# them through /mnt/c makes every build several times slower. S3RE_JOBS: compilers
# at the same time (default 10, half of this computer's threads: heat).
set -e
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
copy=${S3RE_COPY:-$HOME/s3re}
mkdir -p "$copy"
rsync -a --delete "$root/src" "$root/cmake" "$root/CMakeLists.txt" "$root/CMakePresets.json" "$copy/"
cd "$copy"
if [ ! -f build/linux/build.ninja ]; then
    cmake --preset linux -DS3RE_GAME_DIR="$root/Settlers3Ultimate" \
        -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache > configure.log 2>&1 ||
        { tail -40 configure.log; exit 1; }
fi
exec ninja -C build/linux -j "${S3RE_JOBS:-10}" "$@"
