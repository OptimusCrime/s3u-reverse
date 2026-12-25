"""Our film decoder (src/s3re/host/films) against the game's own codec: every
picture, sound sample and colour of all 22 films, a few films at a time.

  python tools/check_films.py [filter] [--jobs 3]

Needs the game's 32-bit ir50_32.dll and Visual Studio (tools/indeo/compare.cpp
is built first, into build/films). No window.
"""

import argparse
import glob
import os
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "Settlers3Ultimate")
OUT = os.path.join(ROOT, "build", "films")
VCVARS = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
SOURCES = [os.path.join("tools", "indeo", "compare.cpp")] + [
    os.path.join("src", "s3re", "host", "films", name) for name in ("indeo5.cpp", "avi_file.cpp", "film_picture.cpp")]


def build():
    os.makedirs(OUT, exist_ok=True)
    program = os.path.join(OUT, "compare.exe")
    command = (f'"{VCVARS}" >nul 2>&1 && cl /nologo /EHsc /O2 /W4 /WX /std:c++20 /D_CRT_SECURE_NO_WARNINGS '
               f'/Isrc\\s3re /Fo:"{OUT}\\\\" /Fe:"{program}" {" ".join(SOURCES)}')
    result = subprocess.run(command, shell=True, cwd=ROOT, capture_output=True, text=True, errors="replace")
    if result.returncode != 0:
        sys.exit(result.stdout + result.stderr)
    return program


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("filter", nargs="?", default="")
    parser.add_argument("--jobs", type=int, default=3)
    args = parser.parse_args()
    films = [f for pattern in (r"S3\ADD\001\*.DAT", r"S3QOTA\ADD\1\DATAP0_*.DAT")
             for f in sorted(glob.glob(os.path.join(GAME, pattern))) if args.filter in f]
    if not films:
        sys.exit("no films")
    start = time.time()
    program = build()

    def check(film):
        result = subprocess.run([program, os.path.join(GAME, "ir50_32.dll"), film], capture_output=True, text=True,
                                errors="replace")
        return film, result.returncode, result.stdout.strip()

    wrong = 0
    with ThreadPoolExecutor(args.jobs) as pool:
        for film, code, said in pool.map(check, films):
            wrong += code != 0
            print(f"{os.path.relpath(film, GAME)}: {'ok' if code == 0 else 'WRONG'}: {said}", flush=True)
    print(f"FILM CHECK {'PASS' if wrong == 0 else 'FAIL'}: {len(films) - wrong} of {len(films)}, {time.time() - start:.0f} s")
    return wrong != 0


if __name__ == "__main__":
    sys.exit(main())
