#!/usr/bin/env python3
"""What a user does and no script of the original's checks covers: the portable program quit
at any moment, and the map scrolled with the right button (docs/portable_plan.md, "macOS").

    python3 tools/check_portable_use.py [--program FILE] [--only quit|scroll] [--quits N] [--starts N] [--jobs N]

quit: SIGTERM, which SDL makes the same event as Cmd+Q, at N different moments of the intro
film, some of the main menu, a loading and a running game, and in the first tenths of a second, when
the window is there but the menus' draw thread is not ready. The program must end by itself with
exit code 0 (at the start also the game's own -1), without a signal or a complaint of the address or undefined checker (S3RE_CHECK; what the
thread checker says is only listed).
scroll: "slot 1.sav" with S3RE_MOUSE_DRAG (src/portable/mouse_drag.cpp): the right button held
and the mouse moved, as events of SDL. The camera must follow, there and back, and must
not without the button. (The input scripts send window messages, which leave out SDL
and the game's mouse device.)

Nothing is compared with the original, so no kept results are needed. macOS and Linux, unseen
(tools/virtual_screen.py). About half a minute on a Mac, two on Linux. Exit code 0: all as it should be.
"""

import argparse
import concurrent.futures
import glob
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import game_lock  # noqa: E402
import portable_launcher  # noqa: E402
import simulate  # noqa: E402
import virtual_screen  # noqa: E402

SAVE = "slot 1.sav"
AFTER_AN_ERROR = 255  # the game's -1 for a thread that ended by an exception (Win32_CThread_Execute)
END_SECONDS = 60      # for the program to end after it was told (a checker makes it slow)
BOX_SECONDS = 8       # the game waits 5 seconds for its draw thread
ERROR_BOX = "message box: Error!: CTimeout"
START_SECONDS = 120   # for the line of the log a moment is counted from
CAMERA = re.compile(r"mouse-drag: (.*): camera (-?\d+),(-?\d+)")
# The way of the drag is 320 x 160 pixels, times the speed in the settings (5), by 8. The first
# movement may be lost while the pointer is being held.
SCROLLED = (150, 75)
# Where a quit comes: (settings changed, savegame, line of the log it is counted from, seconds from there)
PLACES = {"film": ({"Intro": 1}, False, "film: ", 0),
          "menu": ({"Intro": 0}, False, "window: S3", 1.5),  # (nothing in the log says that the menu is there)
          "loading": ({}, True, "load-save: loaded", 0),
          "game": ({}, True, "Step first call", 0),
          "start": ({}, False, "window: S3", 0)}


def start(program, folder, settings, save, extra):
    """The program running in a folder of its own, and where its log is."""
    copy = shutil.copy(program, folder)
    text = simulate.SETTINGS
    for name, value in settings.items():
        text = re.sub(rf'"{name}"=dword:\w+', f'"{name}"=dword:{value:08x}', text)
    with open(os.path.join(folder, "s3re_settings.txt"), "w", encoding="ascii") as f:
        f.write(text)
    findings = os.path.join(folder, "findings")
    env = dict(os.environ, S3RE_HOST_IMAGE=os.path.join(game_lock.game_dir(), "S3.EXE"), S3RE_WINDOWED="1", S3RE_SEED="1",
               UBSAN_OPTIONS=f"log_path='{findings}'", ASAN_OPTIONS=f"halt_on_error=0:log_path='{findings}'",
               TSAN_OPTIONS=f"exitcode=0:log_path='{findings}'", **extra)
    command = portable_launcher.command_of(copy)
    if save:
        env["S3RE_LOAD_SAVE"] = shutil.copy(os.path.join(game_lock.game_dir(), "Save", SAVE), os.path.join(folder, "loaded.sav"))
        command += ["-map", env["S3RE_LOAD_SAVE"].replace("/", "\\")]
    with open(os.path.join(folder, "output.txt"), "w") as output:
        return subprocess.Popen(command, cwd=game_lock.game_dir(), env=env, stdout=output, stderr=output), \
            os.path.join(folder, "s3re.log")


def read(path):
    if not os.path.exists(path):
        return ""
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read()


def wait_for(process, log, line, seconds):
    """Whether the line came into the log while the program ran."""
    end = time.monotonic() + seconds
    while time.monotonic() < end and process.poll() is None:
        if line in read(log):
            return True
        time.sleep(0.02)
    return False


def ended(process, seconds, wanted=(0,)):
    """How the program ended: empty when well."""
    try:
        code = process.wait(seconds)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait()
        return f"still there after {seconds} s"
    return "" if code in wanted else f"signal {-code}" if code < 0 else f"exit code {code}"


def quit_at(program, place, seconds):
    """What went wrong when the program was quit there; empty: nothing. And its folder."""
    settings, save, line, first = PLACES[place]
    folder = tempfile.mkdtemp(prefix="s3re-use-")
    process, log = start(program, folder, settings, save, {})
    try:
        if not wait_for(process, log, line, START_SECONDS):
            return f"never came to '{line}'", folder
        time.sleep(first + seconds)
        if process.poll() is not None:
            return "ended before it was told", folder
        process.send_signal(signal.SIGTERM)
        # (At the start the menus' draw thread misses its window: an error for the game, too.)
        # Then it shows its error box, which on a screen of X11's waits for a click that never comes.
        if place == "start" and wait_for(process, log, ERROR_BOX, BOX_SECONDS):
            process.kill()
            return "", folder
        return ended(process, END_SECONDS, (0, AFTER_AN_ERROR) if place == "start" else (0,)), folder
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()


def scroll(program):
    folder = tempfile.mkdtemp(prefix="s3re-use-")
    process, log = start(program, folder, {"ScrollMode": 0, "ScrollSpeed": 5}, True, {"S3RE_MOUSE_DRAG": "1"})
    try:
        if not wait_for(process, log, "mouse-drag: dragged back", START_SECONDS):
            return "the drag never came to its end", folder
        process.send_signal(signal.SIGTERM)
        wrong = ended(process, END_SECONDS)
    finally:
        if process.poll() is None:
            process.kill()
            process.wait()
    begin, free, there, back = [(int(x), int(y)) for _, x, y in CAMERA.findall(read(log))]
    if wrong:
        return wrong, folder
    if free != begin:
        return f"scrolled without the button: {begin} to {free}", folder
    if any(there[k] - free[k] < SCROLLED[k] or there[k] - back[k] < SCROLLED[k] for k in range(2)):
        return f"the camera did not follow the mouse: {free}, there {there}, back {back}", folder
    return "", folder


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--program", default=simulate.DEFAULT_PROGRAM)
    parser.add_argument("--only", choices=["quit", "scroll"])
    parser.add_argument("--quits", type=int, default=16, help="moments of the film (default 16), and half as many elsewhere")
    parser.add_argument("--starts", type=int, default=6, help="moments of the start (default 6)")
    # (On Xvfb there is no window manager: of two windows only one gets the focus, and the game waits without it.)
    parser.add_argument("--jobs", type=int, default=6 if sys.platform == "darwin" else 1)
    args = parser.parse_args()
    if sys.platform == "win32":
        sys.exit("check_portable_use: for macOS and Linux")
    program = os.path.abspath(args.program)
    tasks = []
    if args.only != "quit":
        tasks.append(("scroll", lambda: scroll(program)))
    if args.only != "scroll":
        others = [place for place in PLACES if place not in ("film", "start")]
        moments = [("film", 0.25 * k) for k in range(args.quits)]
        moments += [(others[k % len(others)], 0.3 * (k // len(others))) for k in range(args.quits // 2)]
        moments += [("start", 0.02 * k) for k in range(args.starts)]
        tasks += [(f"quit, {place} + {seconds:.2f} s", lambda p=place, s=seconds: quit_at(program, p, s))
                  for place, seconds in moments]
    began, bad = time.monotonic(), 0
    with virtual_screen.shown(), concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for (name, _), (wrong, folder) in zip(tasks, pool.map(lambda task: task[1](), tasks)):
            said = [line for path in glob.glob(os.path.join(folder, "findings*")) for line in read(path).splitlines()]
            simulate.read_findings(said)
            # (Two threads at one variable: the original's own, known ones are among them; only listed.)
            if any("AddressSanitizer" in line or "runtime error:" in line for line in said) and not wrong:
                wrong = "a checker complained"
            print(f"{name}: {wrong or 'well'}" + (f"\n  kept: {folder}" if wrong else ""), flush=True)
            bad += bool(wrong)
            if not wrong:
                shutil.rmtree(folder)
    for text, count in sorted(simulate.FINDINGS.items()):
        print(f"finding ({count} times): {text}")
    print(f"PORTABLE USE CHECK {'FAILED' if bad else 'PASS'}: {len(tasks) - bad} of {len(tasks)} well, "
          f"{time.monotonic() - began:.0f} s")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
