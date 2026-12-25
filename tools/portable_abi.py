#!/usr/bin/env python3
"""Does the portable program depend on Microsoft's C++ ABI? Needs nothing but Visual Studio.

    python tools/portable_abi.py [filter ...] [--jobs 5] [--long]

macOS and Linux lay out classes with virtual bases differently, find their virtual functions
differently and give everything other names. clang can compile for such a system here:
the target x86_64-pc-windows-gnu has their C++ ABI (Itanium's), with Microsoft's headers
for the standard library. Compiles every file of build/portable (configured by
tools/build_clang.py --portable) that way into build/abi-obj, reports errors, and, without a filter,
the names no object has although src/s3re or src/portable should: src/platform and the C
and C++ libraries are the only ones that may be missing. The objects can't be linked into a
program (that takes a C++ runtime with that ABI, which Visual Studio does not have).

What it can't find is code that compiles but reads the layout itself; the 64-bit
build has only ui::Vbtable and ui::CompleteElement (screen_element_layout.h) for that.

--long: the other check, that nothing needs Windows' sizes. macOS and Linux have a `long` of 8 bytes,
Windows of 4. Only reads the files (no objects), for a system with that `long` and without _WIN32; the
static_asserts on the records' layouts fail where one contains a `long`, and a format like "%ld" for a
std::int32_t is an error. Microsoft's headers are written for 4 bytes and have errors of their own then
(functions declared differently from what the compiler knows), so only errors in src/ count.
Exit code 0 when all is well.
"""
import argparse
import collections
import concurrent.futures
import glob
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import x64_survey  # noqa: E402
from build_clang import CMAKE  # noqa: E402

BUILD = os.path.join(ROOT, "build", "portable")
OBJECTS = os.path.join(ROOT, "build", "abi-obj")
LLVM = os.path.dirname(x64_survey.CLANG)
FLAGS = ["--target=x86_64-pc-windows-gnu", "-std=c++20", "-O1", "-c", "-ferror-limit=0", "-w",
         "-fms-extensions", "-fms-compatibility", "-fms-compatibility-version=19.50", "-fdelayed-template-parsing",
         "-fno-sized-deallocation", "-nostdinc++", "-mlong-double-64",
         "-D_WIN64=1", "-D_WIN32=1", "-D_M_X64=100", "-D_M_AMD64=100", "-D_MT", "-D_CPPUNWIND=1"]

# --long: Cygwin's `long` has 8 bytes, its other types are as on Windows. The headers' __int64 has to be the
# type the compiler takes for size_t, and that system knows no
# thread_local. _WIN64 is for the headers only: src/ may not use it (windows_names.py).
LONG_FLAGS = ["--target=x86_64-pc-cygwin", "-fsyntax-only", "-D__int64=long", "-Dthread_local=", "-D_ALLOW_KEYWORD_MACROS",
              "-Wformat", "-Werror=format",
              *[f for f in FLAGS if not f.startswith(("--target", "-O", "-c", "-w", "-D_WIN32"))]]
# Their halves for other systems need headers Windows doesn't have (unistd.h): read with _WIN32.
NEEDS_POSIX = ("src/portable/system/files.cpp", "src/portable/program.cpp")


def run(command, env, text=None):
    result = subprocess.run(command, capture_output=True, text=True, errors="replace", env=env, input=text)
    return result.stdout + result.stderr


def unresolved(env):
    """{name: objects} of our own names (namespace s3re, but not s3re::platform) that no object defines."""
    defined, wanted = set(), collections.defaultdict(set)
    objects = glob.glob(os.path.join(OBJECTS, "*.o"))
    for start in range(0, len(objects), 60):
        for line in run([os.path.join(LLVM, "llvm-nm.exe"), "-A", *objects[start:start + 60]], env).splitlines():
            match = re.match(r"(.*\.o):\s*[0-9a-f]*\s+(\w) (.*)$", line)
            if match and match[2] == "U":
                wanted[match[3]].add(os.path.basename(match[1]))
            elif match:
                defined.add(match[3])
    missing = sorted(set(wanted) - defined)
    readable = run([os.path.join(LLVM, "llvm-cxxfilt.exe")], env, "\n".join(missing)).splitlines()
    return {text: wanted[name] for name, text in zip(missing, readable)
            if "s3re::" in text and "s3re::platform::" not in text}


OURS = re.compile(re.escape(os.path.join(ROOT, "src")).replace(re.escape(os.sep), r"[\\/]") + r"[\\/]", re.I)


def object_name(source: str) -> str:
    """Of its whole path: src/portable/system has files named as others."""
    return re.sub(r"[\\/:]+", "_", os.path.relpath(source, ROOT))[:-4] + ".o"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("filter", nargs="*")
    parser.add_argument("--jobs", type=int, default=5)
    parser.add_argument("--long", action="store_true", help="with a `long` of 8 bytes")
    args = parser.parse_args()
    env = x64_survey.environment()
    database = json.loads(subprocess.run([os.path.join(CMAKE, "Ninja", "ninja.exe"), "-C", BUILD, "-t", "compdb"],
                                         capture_output=True, text=True, env=env).stdout)
    entries = [c for c in database if re.search(r"[\\/]s3re\.dir[\\/]", c["output"]) and c["file"].endswith(".cpp")
               and (not args.filter or any(f in c["file"] for f in args.filter))]
    if not args.filter and not args.long:
        shutil.rmtree(OBJECTS, ignore_errors=True)
    os.makedirs(OBJECTS, exist_ok=True)
    system = [i for i in env.get("INCLUDE", env.get("Include", "")).split(";") if i]

    def compile_one(entry):
        # The project's own folders and definitions, as in the real build; its other options are clang-cl's.
        words = re.findall(r"\s(-I|-imsvc|-D)(\S+)", entry["command"])
        options = [o for kind, value in words for o in (("-isystem", value) if kind == "-imsvc" else (kind + value,))]
        options += [o for i in system for o in ("-isystem", i)]
        clang = os.path.join(LLVM, "clang++.exe")
        if args.long:
            if os.path.relpath(entry["file"], ROOT).replace("\\", "/") in NEEDS_POSIX:
                options.append("-D_WIN32=1")
            return entry["file"], run([clang, *LONG_FLAGS, *options, entry["file"]], env)
        target = os.path.join(OBJECTS, object_name(entry["file"]))
        return entry["file"], run([clang, *FLAGS, *options, entry["file"], "-o", target], env)

    started = time.time()
    failed = 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for path, output in pool.map(compile_one, entries):
            errors = [line for line in output.splitlines() if "error: " in line or "PLEASE submit" in line]
            if args.long:
                errors = [line for line in errors if OURS.match(line) or "PLEASE submit" in line]
            failed += bool(errors)
            for line in errors[:5]:
                print(line[:220])
    missing = {} if args.filter or failed or args.long else unresolved(env)
    for name, objects in missing.items():
        print(f"nowhere: {name[:180]} (wanted by {', '.join(sorted(objects)[:3])})")
    print(f"{len(entries)} files, {failed} with errors, {len(missing)} missing names, {time.time() - started:.0f} s")
    return 0 if not failed and not missing else 1


if __name__ == "__main__":
    sys.exit(main())
