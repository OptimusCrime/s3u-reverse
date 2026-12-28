"""Our film decoder (src/s3re/host/films) against the game's own codec: every
picture, sound sample and colour of all 22 films, a few films at a time.

  python tools/check_films.py [filter] [--jobs 3]
  python tools/check_films.py --hashes    what our decoder gives, on any system; kept in build/films/hashes-*.txt
                                          and compared with every other system's there and in tools/indeo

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
GAME = os.environ.get("S3RE_GAME_DIR") or os.path.join(ROOT, "Settlers3Ultimate")
OUT = os.path.join(ROOT, "build", "films")
VCVARS = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars32.bat"
DECODER = [os.path.join("src", "s3re", "host", "films", name) for name in ("indeo5.cpp", "avi_file.cpp", "film_picture.cpp")]


def build(name):
    os.makedirs(OUT, exist_ok=True)
    sources = " ".join([os.path.join("tools", "indeo", f"{name}.cpp")] + DECODER)
    program = os.path.join(OUT, f"{name}.exe" if os.name == "nt" else f"{name}-{sys.platform}")
    command = (f'"{VCVARS}" >nul 2>&1 && cl /nologo /EHsc /O2 /W4 /WX /std:c++20 /D_CRT_SECURE_NO_WARNINGS '
               f'/Isrc\\s3re /Fo:"{OUT}\\\\" /Fe:"{program}" {sources}') if os.name == "nt" else (
               f'clang++ -O2 -std=c++20 -Isrc/s3re -o "{program}" {sources}')
    result = subprocess.run(command, shell=True, cwd=ROOT, capture_output=True, text=True, errors="replace")
    if result.returncode != 0:
        sys.exit(result.stdout + result.stderr)
    return program


def hashes(films, jobs):
    program = build("hash")
    with ThreadPoolExecutor(jobs) as pool:
        said = list(pool.map(lambda film: subprocess.run([program, film], capture_output=True, text=True).stdout.strip(), films))
    lines = [f"{os.path.relpath(film, GAME).replace(os.sep, '/')}: {text}" for film, text in zip(films, said)]
    own = os.path.join(OUT, f"hashes-{sys.platform}.txt")
    with open(own, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print("\n".join(lines))
    wrong = 0
    # (Windows' are in the repository, tools/indeo, for the systems that have no other's in build/films.)
    kept = [path for folder in (OUT, os.path.join(ROOT, "tools", "indeo")) for path in glob.glob(os.path.join(folder, "hashes-*.txt"))]
    for other in kept:
        if other != own:
            theirs = open(other, encoding="utf-8").read().splitlines()
            same = len(set(lines) & set(theirs))
            wrong += same != len(lines)
            print(f"{os.path.basename(other)}: {same} of {len(lines)} the same")
    return wrong != 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("filter", nargs="?", default="")
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("--hashes", action="store_true", help="only what our decoder gives, for another system")
    args = parser.parse_args()
    films = [f for pattern in (("S3", "ADD", "001", "*.DAT"), ("S3QOTA", "ADD", "1", "DATAP0_*.DAT"))
             for f in sorted(glob.glob(os.path.join(GAME, *pattern))) if args.filter in f]
    if not films:
        sys.exit("no films")
    if args.hashes:
        return hashes(films, args.jobs)
    start = time.time()
    program = build("compare")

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
