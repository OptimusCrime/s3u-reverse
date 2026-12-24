#!/usr/bin/env python3
"""Compares in-game pictures of our program with the original's, pixel by pixel.

    python tools/check_screens.py [--build x64/Release] [--host] [--map MAP] [--seed N]
        [--ticks N] [--script tools/input_scripts/screens.txt] [--original-twice]

One game per side, windowed, with the same map, seed and input script; the script's
`screen LABEL` lines (src/s3re/tooling/input_script.cpp) log the hash of the drawn picture
and write it as BMP. --original-twice runs the original against itself: what
differs there depends on the real time, not on our code. Pictures stay in
<bin>/screens-<side>/. Exit code 0: every picture identical and no crash.
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import build_dirs  # noqa: E402
import crash_lines  # noqa: E402
import game_lock  # noqa: E402
import screen_lines  # noqa: E402

# Each tick refreshes one in 64 of the minimap's pixels (CopyDirtyMinimapSlices,
# frame_drawer.cpp), and the side panel's frame is drawn over the minimap's edge when the
# panel is redrawn: which edge pixels were refreshed since then depends on how many frames
# were drawn, so on the real time. At 640x480 the minimap ends before x, y = 140.
MINIMAP_CORNER = 140
MINIMAP_EDGE_PIXELS = 8


def run(side, launcher, bin_dir, args, original):
    folder = os.path.join(bin_dir, f"screens-{side}")
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    command = [launcher, "--windowed", "--window-pos", "0,0", "--fast", "--seed", str(args.seed),
               "--input-script", os.path.abspath(args.script), "--screen-dump", folder,
               "--exit-after-ticks", str(args.ticks), "--timeout", "150"]
    command += ["--original"] if original else ["--host"] if args.host else []
    result = subprocess.run(command + ["--", "-map", args.map], capture_output=True, text=True)
    with open(os.path.join(bin_dir, "s3re.log"), encoding="utf-8", errors="replace") as f:
        log = f.read()
    shutil.copyfile(os.path.join(bin_dir, "s3re.log"), os.path.join(folder, "s3re.log"))
    for line in log.splitlines():
        if "timed out" in line:
            print("   ", line)
    if not original:
        crash_lines.stop_on_crash(log)
    screens = screen_lines.parse(log)
    print(f"  {side}: exit code {result.returncode}, {len(screens)} pictures", flush=True)
    return folder, screens, result.returncode


def difference(a, b):
    """(pixels that differ, their bounding box) of two BMP files of the same size."""
    pictures = [open(path, "rb").read() for path in (a, b)]
    width, height = struct.unpack_from("<ii", pictures[0], 18)
    row = (width * 3 + 3) & ~3
    count, box = 0, [width, height, -1, -1]
    for line in range(height):
        first, second = (p[54 + line * row:54 + line * row + width * 3] for p in pictures)
        if first == second:
            continue
        for x in range(width):
            if first[3 * x:3 * x + 3] != second[3 * x:3 * x + 3]:
                y = height - 1 - line
                count += 1
                box = [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
    return count, box


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build", default="Release")
    parser.add_argument("--host", action="store_true")
    parser.add_argument("--map", default="Map\\MULTI\\384-2-Lakes.map")
    parser.add_argument("--seed", type=int, default=4321)
    parser.add_argument("--ticks", type=int, default=320)
    parser.add_argument("--script", default=os.path.join(ROOT, "tools", "input_scripts", "screens.txt"))
    parser.add_argument("--original-twice", action="store_true")
    args = parser.parse_args()
    ours, original = build_dirs.launchers(args.build)
    with game_lock.held("check_screens"):
        a = run("original", *original, args, True)
        b = run("original2", *original, args, True) if args.original_twice else run("ours", *ours, args, False)
    ok = bool(a[1]) and a[2] == b[2] == 0 and [label for label, _ in a[1]] == [label for label, _ in b[1]]
    if not ok:
        print("  a run failed, or the two made different pictures")
    for (label, value), (_, other) in zip(a[1], b[1]):
        if value == other and value != "unavailable":
            print(f"  {label}: identical ({value.split()[1]})")
            continue
        if value.split()[-1] != other.split()[-1]:
            ok = False
            print(f"  {label}: DIFFERENT ({value} / {other})")
            continue
        count, box = difference(*(os.path.join(folder, label + ".bmp") for folder in (a[0], b[0])))
        if count <= MINIMAP_EDGE_PIXELS and box[2] < MINIMAP_CORNER and box[3] < MINIMAP_CORNER:
            print(f"  {label}: the same but for {count} pixels of the minimap's edge {box}")
            continue
        ok = False
        print(f"  {label}: DIFFERENT, {count} pixels in {box}")
    print("SCREEN CHECK " + ("PASS" if ok else "FAILED"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
