#!/usr/bin/env python3
"""The portable program's files, texts, settings, local times, sockets and
the mix of its sounds on this system against Windows' (docs/portable_plan.md, "Linux").

    python tools/check_portable_system.py [--program-dir FOLDER]

Runs portable_files_check and portable_system_check (src/platform/files_check.cpp,
system_check.cpp, sockets_check.cpp, sound_check.cpp): thousands of random calls, one line
for each result. On Windows they compare ours with Windows' own functions, and the results
are kept in build/portable-checks. On another system there is only ours, and its results must
be the kept ones (of this checkout or another), so run it on Windows first, from the same
sources. Local times: give the time zone Windows has (TZ=Europe/Stockholm). Exit code 0: all
the same.
"""

import argparse
import os
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import portable_launcher  # noqa: E402

WINDOWS = sys.platform == "win32"
KEPT = os.path.join("build", "portable-checks")
# name of the results: (program, arguments before the results' file)
RUNS = {"files-1": ("portable_files_check", ["1", "3000", "-1"]),
        "files-2": ("portable_files_check", ["2", "3000", "-1"]),
        "system": ("portable_system_check", ["3"]),
        "sockets": ("portable_sockets_check", []),
        "sound": ("portable_sound_check", [])}
DEFAULT_FOLDER = (os.path.join(ROOT, "build", "portable", "bin") if WINDOWS else
                  os.path.join(ROOT, "build", "macos", "bin") if sys.platform == "darwin" else
                  os.path.expanduser("~/s3re/build/linux/bin"))


def first_differences(ours, kept):
    """The first lines that differ, as a text."""
    a, b = ours.split(b"\n"), kept.split(b"\n")
    pairs = [(k, x, y) for k, (x, y) in enumerate(zip(a, b)) if x != y]
    lines = [f"  line {k + 1}\n    ours    {x.decode('cp1252', 'replace')}\n    Windows {y.decode('cp1252', 'replace')}"
             for k, x, y in pairs[:10]]
    return "\n".join([f"  {len(pairs)} of {len(b)} lines differ" + (f" ({len(a)} here)" if len(a) != len(b) else ""), *lines])


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--program-dir", default=DEFAULT_FOLDER)
    args = parser.parse_args()
    os.makedirs(os.path.join(ROOT, KEPT), exist_ok=True)
    good = True
    for name, (program, arguments) in RUNS.items():
        path = os.path.join(os.path.abspath(args.program_dir), program + (".exe" if WINDOWS else ""))
        with tempfile.TemporaryDirectory(prefix="s3re-check-") as folder:  # (they write their files here)
            result = subprocess.run([*portable_launcher.command_of(path), *arguments, "results.txt"], cwd=folder,
                                    capture_output=True, text=True, errors="replace")
            with open(os.path.join(folder, "results.txt"), "rb") as f:
                ours = f.read()
            if WINDOWS:
                same = result.returncode == 0
                text = "" if same else result.stdout[-3000:]
                shutil.copy(os.path.join(folder, "results.txt"), os.path.join(ROOT, KEPT, name + ".txt"))
            else:
                kept = [path for path in ([os.path.join(c, KEPT, name + ".txt") for c in build_dirs.checkouts()] +
                                        [os.path.join(build_dirs.main_checkout(), "evidence", "system", "portable-checks", name + ".txt")])
                        if os.path.exists(path)]
                if not kept:
                    print(f"{name}: no results kept on Windows")
                    good = False
                    continue
                with open(kept[0], "rb") as f:
                    windows = f.read()
                # (Results kept before 2027-01-01 also compare texts, which the program no longer does.)
                windows = b"".join(line for line in windows.splitlines(True) if not line.startswith(b"compare "))
                same = result.returncode == 0 and ours == windows
                text = "" if same else first_differences(ours, windows)
        print(f"{name}: {'the same' if same else 'DIFFERENT'}, {ours.count(b'%c' % 10)} results\n{text}".rstrip())
        good &= same
    print("PORTABLE SYSTEM CHECK " + ("PASS" if good else "FAILED"))
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
