#!/bin/bash
# Builds the portable program in WSL (docs/portable_plan.md), from Windows:
#   wsl -d Ubuntu -u dev -- bash tools/wsl_build.sh [options] [ninja arguments]
# The sources are copied to Linux's own disk first (only what changed): reading
# them through /mnt/c makes every build several times slower. S3RE_JOBS: compilers
# at the same time (default 10, half of this computer's threads: heat).
#
# Options, each with a build folder of its own (build/linux-undefined, build/linux-gcc-O0, ...):
#   --check undefined|address|alignment|thread   clang's checks built in
#   --gcc      GCC instead of clang
#   --arm64    for ARM64 (runs with qemu-aarch64)
#   -O0        without optimizing
set -e
root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
copy=${S3RE_COPY:-$HOME/s3re}
name=linux
options=()
while [ $# -gt 0 ]; do
    case "$1" in
    --check) name+=-$2; options+=("-DS3RE_CHECK=$2"); shift ;;
    --gcc) name+=-gcc; options+=(-DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++) ;;
    --arm64) name+=-arm64; options+=("-DCMAKE_TOOLCHAIN_FILE=$copy/cmake/arm64-linux.cmake") ;;
    -O0) name+=-O0; options+=("-DCMAKE_CXX_FLAGS_RELEASE=-O0 -DNDEBUG") ;;
    *) break ;;
    esac
    shift
done
mkdir -p "$copy"
rsync -a --delete "$root/src" "$root/cmake" "$root/CMakeLists.txt" "$root/CMakePresets.json" "$copy/"
cd "$copy"
# Libraries another build folder has downloaded already are not downloaded again.
for library in sdl freetype stb googletest mbedtls; do
    for source in "$copy" "$HOME/s3re"; do
        have=$source/build/linux/_deps/$library-src
        if [ -d "$have" ] && [ "$have" != "$copy/build/$name/_deps/$library-src" ]; then
            options+=("-DFETCHCONTENT_SOURCE_DIR_${library^^}=$have")
            break
        fi
    done
done
if [ ! -f "build/$name/build.ninja" ]; then
    cmake --preset linux -B "build/$name" -DS3RE_GAME_DIR="$root/Settlers3Ultimate" "${options[@]}" \
        -DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache > "configure-$name.log" 2>&1 ||
        { tail -40 "configure-$name.log"; exit 1; }
fi
exec ninja -C "build/$name" -j "${S3RE_JOBS:-10}" "$@"
