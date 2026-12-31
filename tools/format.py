#!/usr/bin/env python3
"""Format our C++ with clang-format (.clang-format, docs/coding_style.md section 5).

    python tools/format.py            format every file
    python tools/format.py --check    change nothing, exit code 1 if a file is not formatted

Takes seconds. Generated files are left alone (.clang-format-ignore). Another version of clang-format can
format differently, so the version is fixed: the one in Visual Studio's folder, elsewhere
`pip install clang-format==20.1.8` (the workflow .github/workflows/checks.yml does that).
"""
import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VERSION = "20.1.8"
VISUAL_STUDIO = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang-format.exe"


def program():
    found = VISUAL_STUDIO if os.path.exists(VISUAL_STUDIO) else shutil.which("clang-format")
    if not found:
        sys.exit(f"no clang-format: pip install clang-format=={VERSION}")
    version = subprocess.run([found, "--version"], capture_output=True, text=True, check=True).stdout
    if VERSION not in version:
        sys.exit(f"{version.strip()}: version {VERSION} is needed (pip install clang-format=={VERSION})")
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--check", action="store_true", help="change nothing, name the files that are not formatted")
    args = parser.parse_args()
    listed = subprocess.run(["git", "ls-files", "-co", "--exclude-standard", "--", "src"], cwd=ROOT, capture_output=True,
                            text=True, check=True).stdout.splitlines()
    files = [f for f in listed if f.endswith((".cpp", ".h")) and os.path.exists(os.path.join(ROOT, f))]
    command = [program(), *(["--dry-run", "-Werror"] if args.check else ["-i"])]

    def run(part):
        return subprocess.run([*command, *part], cwd=ROOT, capture_output=True, text=True, errors="replace")

    parts = [files[i:i + 40] for i in range(0, len(files), 40)]
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        results = list(pool.map(run, parts))
    output = "".join(r.stderr for r in results)
    wrong = sorted(set(re.findall(r"^(\S.*?):\d+:\d+: error: code should be clang-formatted", output, re.M)))
    for name in wrong:
        print(f"not formatted: {name}")
    failed = any(r.returncode for r in results)
    if failed and not wrong:
        print(output[:4000])
    print(f"{len(files)} files" + (f", {len(wrong)} not formatted (python tools/format.py)" if args.check else ""))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
