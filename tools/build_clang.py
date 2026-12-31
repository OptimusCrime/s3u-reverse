#!/usr/bin/env python3
"""Build the 64-bit program with clang instead of Microsoft's compiler (still for
Windows; step 1 of docs/portable_plan.md): build/x64-clang/bin/s3re.exe.

python tools/build_clang.py [--jobs 10] [--configure] [--portable] [--check undefined|address|alignment|unused]

--portable: step 2, the simulation alone without Windows' headers and functions
(src/portable instead): build/portable/bin/s3re.exe, for tools/simulate.py.

--check: clang's own checks built in, in a folder of its own (build/portable-undefined,
...-address, ...-alignment). undefined also without --portable (build/x64-clang-undefined,
for multiplayer: `--build x64-clang-undefined/`); the others need --portable, because
the ordinary program's crash log catches the exceptions the memory check itself uses.
unused builds without optimization, for tools/unused_functions.py.
A finding goes to the program's stderr or to log_path in
UBSAN_OPTIONS / ASAN_OPTIONS; tools/simulate.py shows them.

Uses the clang and Ninja that come with Visual Studio. The errors are printed;
everything goes to build/log-<name>.txt.
"""

from __future__ import annotations

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import time

import build_dirs
import x64_survey

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CMAKE = (r"C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions"
         r"\Microsoft\CMake")

# clang's options and the libraries of its runtime (lld-link doesn't find them by itself).
CHECKS = {
    "undefined": ("-fsanitize=undefined,float-cast-overflow -fno-sanitize=vptr,function,alignment",
                  ["clang_rt.ubsan_standalone-x86_64.lib", "clang_rt.ubsan_standalone_cxx-x86_64.lib"]),
    # (Packed structs are read byte by byte or as ARM allows it; this one finds the pointers into them.)
    "alignment": ("-fsanitize=alignment",
                  ["clang_rt.ubsan_standalone-x86_64.lib", "clang_rt.ubsan_standalone_cxx-x86_64.lib"]),
    # (Without its checks of the stack: with them this compiler's `throw;` in a catch (...) inside another
    # function's frame ends the program in the C++ runtime, also in a program of twenty lines, 2026-12-28.)
    "address": ("-fsanitize=address -fsanitize-recover=address -mllvm -asan-stack=0", ["clang_rt.asan_dynamic-x86_64.lib",
                                       "/wholearchive:clang_rt.asan_static_runtime_thunk-x86_64.lib"]),
}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--target", default="all", help="only this program (portable_drawing_check, s3re)")
    parser.add_argument("--jobs", type=int, default=10)
    parser.add_argument("--configure", action="store_true", help="run CMake's configuration again")
    parser.add_argument("--portable", action="store_true", help="the program without Windows' functions")
    parser.add_argument("--check", choices=[*sorted(CHECKS), "unused"], help="with this check built in")
    args = parser.parse_args()
    args.portable = args.portable or args.check in ("address", "alignment", "unused")
    name = "portable" if args.portable else "x64-clang"
    build = os.path.join(ROOT, "build", name)
    options = "-DS3RE_PORTABLE=ON" if args.portable else "-DS3RE_HIGH_ADDRESSES=ON"
    if args.check == "unused":
        name += "-unused"
        build = os.path.join(ROOT, "build", name)
        options += ' "-DCMAKE_CXX_FLAGS_RELEASE=/Od /Gy /Gw /DNDEBUG"'
    elif args.check:
        name += f"-{args.check}"
        build = os.path.join(ROOT, "build", name)
        runtime = " ".join(CHECKS[args.check][1])
        options += (f' "-DCMAKE_CXX_FLAGS={CHECKS[args.check][0]} -gline-tables-only -gcodeview /EHsc" "-DCMAKE_EXE_LINKER_FLAGS=/DEBUG {runtime}"'
                    f' "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded"')
    # Libraries the main checkout has downloaded already are not downloaded again (a worktree's first build).
    for library in ("sdl", "freetype", "stb", "googletest"):
        have = os.path.join(build_dirs.main_checkout(), "build", "portable", "_deps", f"{library}-src")
        if os.path.isdir(have) and not os.path.isdir(os.path.join(build, "_deps", f"{library}-src")):
            options += f' "-DFETCHCONTENT_SOURCE_DIR_{library.upper()}={have.replace(os.sep, "/")}"'
    clang = x64_survey.CLANG.replace("\\", "/").replace("/Llvm/bin/", "/Llvm/x64/bin/")
    ninja = os.path.join(CMAKE, "Ninja", "ninja.exe")
    cmake = os.path.join(CMAKE, "CMake", "bin", "cmake.exe")
    commands = []
    if args.configure or not os.path.exists(os.path.join(build, "build.ninja")):
        commands.append(f'"{cmake}" -S "{ROOT}" -B "{build}" -G Ninja -DCMAKE_MAKE_PROGRAM="{ninja}" '
                        f'-DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER="{clang}" -DCMAKE_C_COMPILER="{clang}" '
                        f"{options}")
    commands.append(f'"{ninja}" -C "{build}" -j {args.jobs} -k 0 {args.target}')
    os.makedirs(build, exist_ok=True)
    script = os.path.join(build, "build.bat")
    with open(script, "w", encoding="ascii") as f:
        f.write(f'@call "{x64_survey.VCVARS}" >nul\n' + "".join(f"{c}\n@if errorlevel 1 exit /b 1\n" for c in commands))
    start = time.time()
    log = os.path.join(ROOT, "build", f"log-{name}.txt")
    with open(log, "w", encoding="utf-8") as f:
        code = subprocess.run(["cmd", "/c", script], stdout=f, stderr=subprocess.STDOUT).returncode
    text = open(log, encoding="utf-8", errors="replace").read()
    errors = sorted(set(re.findall(r"^.*(?:error:|error LNK|undefined symbol|CMake Error|ninja: error).*$", text, re.M)))
    for line in errors[:40]:
        print(line[:260])
    if args.check == "address" and code == 0:  # its runtime is a DLL
        runtimes = os.path.join(os.path.dirname(os.path.dirname(clang)), "lib", "clang", "*", "lib", "windows")
        for dll in glob.glob(os.path.join(runtimes, "clang_rt.asan_dynamic-x86_64.dll")):
            shutil.copy(dll, os.path.join(build, "bin"))
    print(f"exit {code}, {len(errors)} different errors, {time.time() - start:.0f} s; log build/log-{name}.txt")
    return code


if __name__ == "__main__":
    sys.exit(main())
