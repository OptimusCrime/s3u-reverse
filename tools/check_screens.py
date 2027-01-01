#!/usr/bin/env python3
"""Compares in-game pictures of our program with the original's, pixel by pixel.

    python tools/check_screens.py [--build portable/] [--host] [--map MAP | --save "slot 1.sav"] [--seed N]
        [--ticks N] [--script tools/input_scripts/screens.txt] [--runs N] [--original-twice]

One game per side, windowed, with the same map, seed and input script; the script's
`screen LABEL` lines (src/s3re/tooling/input_script.cpp) log the hash of the drawn picture
and write it as BMP. --original-twice runs the original against itself: what
differs there depends on the real time, not on our code.

--runs N, for scripts with such pictures: a picture that differs is compared with up to N
runs of the original, and passes when every pixel is as in one of them; pictures that still
differ get up to N runs of ours. (Water and plants move with the clock, and only parts of
the picture are redrawn, so what is seen depends on which frames were drawn. A real
difference shows in every run.)

Pictures stay in <bin>/screens-<side>/, the original's also in build/screen_cache (one
folder per script, game, tooling version and run; those of the other worktrees are used
too). Exit code 0: every picture passed and no crash.

On Linux (in WSL) ours is the portable program, on a screen of its own
(tools/virtual_screen.py), and the original's pictures are the ones kept on Windows:
--only-original makes them there. --original-version N takes those of an older tooling
version.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))

import build_dirs  # noqa: E402
import crash_lines  # noqa: E402
import game_lock  # noqa: E402
import portable_launcher  # noqa: E402
import screen_lines  # noqa: E402
import simulate  # noqa: E402
import trace_cache  # noqa: E402
import virtual_screen  # noqa: E402

# Each tick refreshes one in 64 of the minimap's pixels, the same place in every 8 x 8
# cell (CopyDirtyMinimapSlices, frame_drawer.cpp), and the side panel's frame is drawn over
# the minimap's edge when the panel is redrawn. Which of these slices were refreshed since
# then depends on how many frames were drawn, so on the real time. So pixels of the minimap
# may differ when they all belong to at most this many slices.
MINIMAP_SLICES = 3
MINIMAP = re.compile(r"\] minimap: (\S+) (-?\d+),(-?\d+) (\d+)")
CACHE = os.path.join("build", "screen_cache")
WINDOWS = sys.platform == "win32"
OLDEST_KEPT = 38  # tooling version of the oldest pictures in evidence/


RACES = ["roman", "egyptian", "asian", "amazon"]
GOODS = ["low", "medium", "high"]


def game_options(args):
    """The launcher's options for the kind of game."""
    options = [["--random-map", args.random_map], ["--race", args.race], ["--computer-race", args.computer_race],
               ["--goods", args.goods], ["--computers", args.computers and str(args.computers)],
               ["--spell-test", args.spell_test and str(args.spell_test)],
               ["--trade-test", args.trade_test and str(args.trade_test)],
               ["--menu-mission", args.mission and str(args.mission)]]
    return [word for option in options if option[1] for word in option]


def game_environment(args):
    """The same for the portable program (src/launcher/launcher.cpp makes these variables)."""
    env = {}
    if args.random_map or args.race or args.goods or args.computers:
        place = (args.random_map or "0").split(",") + ["0", "0"]
        env["S3RE_RANDOM_MAP"] = ",".join(map(str, [
            *place[:3], args.seed if args.random_map else 0, GOODS.index(args.goods) + 1 if args.goods else 0,
            RACES.index(args.race) if args.race else 255, args.computers or 0, 1 if args.random_map else 2]))
    if args.computer_race:
        env["S3RE_COMPUTER_RACE"] = str(RACES.index(args.computer_race))
    if args.spell_test:
        env["S3RE_SPELL_TEST"] = str(args.spell_test)
    if args.trade_test:
        env["S3RE_TRADE_TEST"] = str(args.trade_test)
    if args.mission:
        env.update(S3RE_MENU_SCRIPT="mission", S3RE_MENU_MISSION=str(args.mission))
    return env


def cache_folder(args, bin_dir, number):
    """Where the pictures of the original's run `number` (from 1) are kept."""
    with open(args.script, encoding="utf-8") as f:
        script = [line.split("#")[0].strip() for line in f if line.split("#")[0].strip()]
    save = trace_cache.sha256(os.path.join(game_lock.game_dir(), "Save", args.save)) if args.save else ""
    versions = trace_cache.dll_versions(bin_dir) if WINDOWS else trace_cache.source_versions()
    if args.original_version:
        versions = (versions[0], args.original_version)

    def name_of(version):
        key = [script, args.map, args.save, save, args.seed, args.ticks, (versions[0], version)]
        if game_options(args):
            key.append(game_options(args))
        name = hashlib.sha256(json.dumps(key, default=str).encode()).hexdigest()[:20]
        return name if number == 1 else f"{name}-{number}"

    # For good (tools/evidence.py): the newest, also from before a change of the tooling.
    if not args.original_version and not args.no_cache:
        for version in range(versions[1], OLDEST_KEPT - 1, -1):
            for_good = os.path.join(build_dirs.main_checkout(), "evidence", "screens", name_of(version))
            if os.path.isdir(for_good):
                return for_good
    name = os.path.join(CACHE, name_of(versions[1]))
    kept = [os.path.join(checkout, name) for checkout in build_dirs.checkouts()]
    return next(filter(os.path.isdir, kept), kept[0])


def run_portable(program, folder, args):
    """The portable program (docs/portable_plan.md): settings by environment, no launcher."""
    settings = os.path.join(folder, "settings.txt")
    with open(settings, "w") as f:
        f.write(simulate.SETTINGS)
    env = dict(os.environ, S3RE_WINDOWED="1", S3RE_FAST="1", S3RE_SEED=str(args.seed), S3RE_SETTINGS=settings,
               S3RE_INPUT_SCRIPT=os.path.abspath(args.script), S3RE_SCREEN_DUMP=folder,
               S3RE_EXIT_AFTER_TICKS=str(args.ticks), S3RE_EXIT_AFTER_SECONDS=str(args.seconds))
    env.update(game_environment(args))
    start = args.map
    if args.save:  # a copy, given as the map too, as s3re_launcher does
        start = env["S3RE_LOAD_SAVE"] = os.path.join(folder, "loaded.sav")
        shutil.copyfile(os.path.join(game_lock.game_dir(), "Save", args.save), start)
        start = start.replace("/", "\\")
    command = portable_launcher.command_of(program)
    if not args.mission:
        command += ["-map", start]
    return subprocess.run(command, cwd=game_lock.game_dir(), env=env, capture_output=True, text=True)


def run(side, launcher, bin_dir, args, original, number=1):
    folder = os.path.join(bin_dir, f"screens-{side}")
    kept = cache_folder(args, bin_dir, number) if original else None
    if kept and os.path.isdir(kept) and not args.no_cache:
        with open(os.path.join(kept, "s3re.log"), encoding="utf-8", errors="replace") as f:
            screens = screen_lines.parse(f.read())
        print(f"  {side}: {len(screens)} pictures kept from an earlier run")
        return kept, screens, 0
    if original and not WINDOWS:
        print(f"  {side}: no pictures kept on Windows ({os.path.basename(kept)})")
        return folder, [], 1
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    command = [launcher, "--windowed", "--window-pos", "0,0", "--fast", "--seed", str(args.seed),
               "--input-script", os.path.abspath(args.script), "--screen-dump", folder,
               "--exit-after-ticks", str(args.ticks),
               "--timeout", str(args.seconds)]
    command += ["--original"] if original else ["--host"] if args.host else []
    command += game_options(args)
    if args.mission:
        command += ["--menu-script", "mission"]
    else:
        command += ["--load-save", args.save] if args.save else ["--", "-map", args.map]
    if args.portable and not original:
        bin_dir = os.path.dirname(launcher)
        result = run_portable(launcher, folder, args)
    else:
        result = subprocess.run(command, capture_output=True, text=True)
    with open(os.path.join(bin_dir, "s3re.log"), encoding="utf-8", errors="replace") as f:
        log = f.read()
    shutil.copyfile(os.path.join(bin_dir, "s3re.log"), os.path.join(folder, "s3re.log"))
    for line in log.splitlines():
        if "timed out" in line or "the window lost the focus" in line:  # (then it doesn't draw)
            print("   ", line)
    if not original:
        crash_lines.stop_on_crash(log)
    if result.returncode != 0:
        print("   ", "\n    ".join((result.stdout + result.stderr).strip().splitlines()[-4:]))
    screens = screen_lines.parse(log)
    print(f"  {side}: exit code {result.returncode}, {len(screens)} pictures", flush=True)
    if not screens or result.returncode != 0 or "timed out" in log:  # (the next run writes s3re.log anew)
        failed = os.path.join(ROOT, "build", "screens-failed-" + time.strftime("%Y%m%d-%H%M%S") + f"-{side}.log")
        shutil.copyfile(os.path.join(bin_dir, "s3re.log"), failed)
        print(f"    log kept: {failed}")
    if kept and result.returncode == 0 and screens:
        shutil.rmtree(kept, ignore_errors=True)
        shutil.copytree(folder, kept)
    return folder, screens, result.returncode


def read_picture(path):
    with open(path, "rb") as f:
        data = f.read()
    width, height = struct.unpack_from("<ii", data, 18)
    return width, height, data[54:]


def difference(ours, originals, minimap):
    """(pixels of `ours` that are in none of `originals`, their bounding box, the minimap
    slices they are in or None when one is outside the minimap); BMP files of one size."""
    width, height, pixels = read_picture(ours)
    others = [read_picture(path)[2] for path in originals]
    row = (width * 3 + 3) & ~3
    count, box, slices = 0, [width, height, -1, -1], set()
    for line in range(height):
        first = pixels[line * row:line * row + width * 3]
        seconds = [other[line * row:line * row + width * 3] for other in others]
        if first in seconds:
            continue
        y = height - 1 - line
        for x in range(width):
            if any(first[3 * x:3 * x + 3] == second[3 * x:3 * x + 3] for second in seconds):
                continue
            count += 1
            box = [min(box[0], x), min(box[1], y), max(box[2], x), max(box[3], y)]
            left, top, size = minimap
            r = y - top
            c = x - left - (size - 1 - r) // 2  # row r of the rhombus (MinimapIndex)
            if slices is not None and 0 <= r < size and 0 <= c < size:
                slices.add((r % 8, c % 8))
            else:
                slices = None
    return count, box, slices


def verdict(label, ours, originals):
    """(passed, text) for one picture of a run of ours against runs of the original."""
    folder, screens, minimaps = ours
    value = screens[label]
    if value != "unavailable" and any(value == other[1].get(label) for other in originals):
        return True, f"identical ({value.split()[1]})"
    sizes = {other[1][label].split()[-1] for other in originals}
    if sizes != {value.split()[-1]}:
        return False, f"DIFFERENT ({value} / {originals[0][1][label]})"
    count, box, slices = difference(os.path.join(folder, label + ".bmp"),
                                    [os.path.join(other[0], label + ".bmp") for other in originals],
                                    minimaps.get(label, (0, 0, 0)))
    if count == 0:
        return True, f"every pixel as in one of {len(originals)} runs of the original"
    if slices is not None and len(slices) <= MINIMAP_SLICES:
        return True, f"the same but for {count} pixels in {len(slices)} of the minimap's 64 slices"
    return False, f"DIFFERENT, {count} pixels in {box}"


def side_by_side(label, count_box, ours, originals, name):
    """An enlarged picture of the differing place: ours, then each run of the original
    (build/screens-failed/<name>-<label>.png)."""
    files = [os.path.join(ours[0], label + ".bmp")] + [os.path.join(o[0], label + ".bmp") for o in originals]
    data = [open(f, "rb").read() for f in files]
    width, height = struct.unpack_from("<ii", data[0], 18)
    height = abs(height)
    if any(struct.unpack_from("<ii", d, 18) != struct.unpack_from("<ii", data[0], 18) for d in data):
        return None
    bottom_up = struct.unpack_from("<i", data[0], 22)[0] > 0
    x0, y0, x1, y1 = count_box
    margin, zoom = 16, 6
    x0, y0, x1, y1 = max(0, x0 - margin), max(0, y0 - margin), min(width, x1 + margin), min(height, y1 + margin)
    if (x1 - x0) * len(data) * zoom > 4000:
        zoom = max(1, 4000 // ((x1 - x0) * len(data)))
    stride, start = (width * 3 + 3) & ~3, struct.unpack_from("<I", data[0], 10)[0]
    rows = []
    for y in range(y0, y1):
        row = b""
        for d in data:
            at = start + (height - 1 - y if bottom_up else y) * stride
            row += b"".join(d[at + 3 * x:at + 3 * x + 3][::-1] * zoom for x in range(x0, x1)) + b"\xff\x00\xff" * 4
        rows += [row] * zoom
    folder = os.path.join(ROOT, "build", "screens-failed")
    os.makedirs(folder, exist_ok=True)
    out = os.path.join(folder, f"{name}-{label}.png")

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    header = struct.pack(">IIBBBBB", ((x1 - x0) * zoom + 4) * len(data), len(rows), 8, 2, 0, 0, 0)
    with open(out, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + r for r in rows)))
                + chunk(b"IEND", b""))
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--build", default="portable/")
    parser.add_argument("--host", action="store_true", default=True)
    parser.add_argument("--portable", metavar="PROGRAM", nargs="?",
                        const=os.path.join(ROOT, "build", "portable", "bin", "s3re.exe"),
                        help="ours is the portable program (default: build/portable/bin/s3re.exe)")
    parser.add_argument("--map", default="Map\\MULTI\\384-2-Lakes.map")
    parser.add_argument("--save", help='a savegame instead of a new game ("slot 1.sav")')
    parser.add_argument("--random-map", metavar="SIZE,SYMMETRY", help="a random map instead of --map's landscape")
    parser.add_argument("--race", choices=RACES, help="your race (not with --save)")
    parser.add_argument("--computer-race", choices=RACES, help="every computer player's race")
    parser.add_argument("--goods", choices=GOODS, help="the start goods")
    parser.add_argument("--computers", type=int, help="this many computer players instead of the map's")
    parser.add_argument("--spell-test", type=int, metavar="TICK", help="every spell and a catapult fight from this tick")
    parser.add_argument("--trade-test", type=int, metavar="TICK", help="a marketplace and a harbour with routes")
    parser.add_argument("--mission", type=int, metavar="1..72",
                        help="a campaign mission, started through the menus (their pictures are compared too)")
    parser.add_argument("--seed", type=int, default=4321)
    parser.add_argument("--ticks", type=int, default=320)
    parser.add_argument("--seconds", type=int, default=300, help="time-out per run (default 300)")
    parser.add_argument("--script", default=os.path.join(ROOT, "tools", "input_scripts", "screens.txt"))
    parser.add_argument("--original-twice", action="store_true")
    parser.add_argument("--runs", type=int, default=1, help="runs of each side to compare, at most (default 1)")
    parser.add_argument("--only-original", action="store_true", help="only make (and keep) the original's pictures")
    parser.add_argument("--no-cache", action="store_true", help="run the original even when its pictures are kept")
    parser.add_argument("--original-version", type=int, metavar="N", help="the kept pictures of this tooling version")
    args = parser.parse_args()
    ours, original = build_dirs.launchers(args.build)
    if not WINDOWS:
        args.portable = args.portable or simulate.DEFAULT_PROGRAM
    if args.portable:
        ours = (os.path.abspath(args.portable), os.path.dirname(os.path.abspath(args.portable)))
    if not WINDOWS:  # a folder of its own for each check, so that several can run at once
        folder = os.path.join(os.path.dirname(ours[1]), "screens")
        os.makedirs(folder, exist_ok=True)
        folder = tempfile.mkdtemp(dir=folder)
        ours = (shutil.copy(ours[0], folder), folder)
        print(f"  pictures and log: {folder}")
    originals, open_labels, ok, notes = [], None, True, {}

    def add(side, launcher, original, number):
        """One run: (folder, {label: hash}, {label: the minimap's place}), or None."""
        folder, screens, code = run(side, *launcher, args, original, number)
        if code != 0 or not screens:
            return None
        with open(os.path.join(folder, "s3re.log"), encoding="utf-8", errors="replace") as f:
            minimaps = {m[1]: tuple(map(int, m.groups()[1:])) for m in MINIMAP.finditer(f.read())}
        return folder, dict(screens), minimaps

    with game_lock.held("check_screens"), virtual_screen.shown():
        originals.append(add("original", original, True, 1))
        if args.only_original:
            return 0 if originals[0] else 1
        for number in range(1, args.runs + 1):
            mine = add("original2", original, True, 2) if args.original_twice else add("ours", ours, False, 1)
            if mine is None or originals[0] is None or list(mine[1]) != list(originals[0][1]):
                print("  a run failed, or the two made different pictures")
                ok = False
                break
            open_labels = list(mine[1]) if open_labels is None else open_labels
            while True:
                results = {label: verdict(label, mine, originals) for label in open_labels}
                notes.update({label: text for label, (_, text) in results.items()})
                failed = [label for label, (passed, _) in results.items() if not passed]
                more_kept = WINDOWS or os.path.isdir(cache_folder(args, original[1], len(originals) + 1))
                if not failed or len(originals) >= args.runs or not more_kept:
                    break
                print(f"  {len(failed)} pictures differ: the original once more")
                more = add(f"original{len(originals) + 1}", original, True, len(originals) + 1)
                if more is None or list(more[1]) != list(originals[0][1]):
                    print("  a run of the original failed")
                    ok = False
                    break
                originals.append(more)
            for label in failed:
                count, box, _ = difference(os.path.join(mine[0], label + ".bmp"),
                                           [os.path.join(o[0], label + ".bmp") for o in originals], (0, 0, 0)) \
                    if mine[1][label] != "unavailable" else (0, None, None)
                if count:
                    name = f"{args.build.replace('/', '-')}-{os.path.splitext(args.save or os.path.basename(args.map))[0]}"
                    side_by_side(label, box, mine, originals, name.replace(" ", ""))
            open_labels = failed
            if not failed or not ok:
                break
            if number < args.runs:
                print(f"  {len(failed)} pictures differ: ours once more")
    for label, text in notes.items():
        print(f"  {label}: {text}")
    ok = ok and open_labels == []
    print("SCREEN CHECK " + ("PASS" if ok else "FAILED"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
