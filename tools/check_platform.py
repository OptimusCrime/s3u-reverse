"""The portable program's two platforms on Windows compared: Windows' own functions
(src/platform/platform_windows.cpp) and SDL (platform_sdl.cpp, locale_standard.cpp).

  python tools/check_platform.py [formats|sound|window]

Both do the same (src/platform/platform_check.cpp): real key presses and mouse movements,
pictures on the whole screen, the pointer, dates, numbers and the time zone; every line they
print must be the same. `window` takes the screen, the mouse and the keyboard for about 40
seconds (under the game lock) and sends nothing when its window is not in front.
Programs: python tools/build_clang.py --portable. Output: build/platform-check/.

On Linux (WSL) SDL is compared with what Windows gave in an earlier run (build/platform-check/
of any worktree), on a screen of its own as large as that one (tools/virtual_screen.py, with
the X server's keys: src/platform/platform_check_input_x11.cpp). LANG and TZ should be the
Windows user's, S3RE_KEYBOARD names the keyboard ("no", the default, is Norwegian).
"""

import os
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import build_dirs  # noqa: E402
import game_lock  # noqa: E402
import virtual_screen  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "platform-check"
NAMES = {"windows": "platform_check_windows.exe", "sdl": "platform_check.exe"}
WINDOWS = sys.platform == "win32"
PROGRAMS = ROOT / "build/portable/bin" if WINDOWS else Path(os.environ.get("S3RE_COPY", "~/s3re")).expanduser() / "build/linux/bin"


def kept(name):
    """What an earlier run on Windows wrote."""
    files = [Path(checkout, "build/platform-check", name) for checkout in build_dirs.checkouts()]
    files = [f for f in files if f.exists()] or [
        f for f in [Path(build_dirs.main_checkout(), "evidence/system/platform-check", name)] if f.exists()]
    if not files:
        sys.exit(f"no {name} of a run on Windows (python tools/check_platform.py there)")
    return max(files, key=os.path.getmtime)


def run(kind, *arguments):
    if not WINDOWS and kind == "windows":
        return kept(f"windows-{arguments[0]}.txt").read_text(encoding="utf-8").splitlines()
    program = PROGRAMS / (NAMES[kind] if WINDOWS else Path(NAMES[kind]).stem)
    done = subprocess.run([program, *arguments], capture_output=True, timeout=90)
    text = done.stdout.decode("utf-8", "replace").replace("\r", "")
    (OUT / f"{kind if WINDOWS else 'linux'}-{arguments[0]}.txt").write_text(text, encoding="utf-8")
    if done.stderr:
        print(f"{kind}: {done.stderr.decode('utf-8', 'replace').strip()[-300:]}")
    if done.returncode != 0:
        print(f"{kind}: exit code {done.returncode}")
    return text.splitlines()


PUNCTUATION = re.compile(r"key (?:ba|bb|bc|bd|be|bf|c0|db|dc|dd|de|df|e2)/")


def accepted(line):
    """Without the differences described in docs/portable_plan.md."""
    if line.startswith(("alt gr", "key 138")):
        line = re.sub(r" key 11/01d (down|up)", "", line)
    if line.startswith("after the messages"):
        line = line.replace(" key 0d/01c up", "")  # (the key that closed the last one)
    if line.startswith("control 01a"):
        line = line.replace(" letter 001b", "")
    line = re.sub(r" (letter 000[8d]) (letter [0-9a-f]+)", r" \2 \1", line)
    return PUNCTUATION.sub("key ../", line)


# On Linux (docs/portable_plan.md): what Alt Gr writes is the keyboard layout's affair; X keeps an
# accent and the key after it to itself until it has made one letter of them; Ctrl with the
# space bar is no character; the arrow is the desktop's own.
LINUX = re.compile(r"alt gr|key 01[bc]:|shift 0(0[de]|1[bc]):|control 039:|pointer \d+x\d+ hot (0,0|3,1) ")


def compare(title, windows, sdl):
    windows, sdl = ([accepted(line) for line in lines] for lines in (windows, sdl))
    count = max(len(windows), len(sdl))
    different = 0
    for k in range(count):
        a = windows[k] if k < len(windows) else "(nothing)"
        b = sdl[k] if k < len(sdl) else "(nothing)"
        if a != b and not (not WINDOWS and LINUX.match(a) and LINUX.match(b)):
            different += 1
            print(f"  Windows  {a}\n  SDL      {b}")
    print(f"{title}: {count - different} of {count} lines the same")
    return different == 0


def compare_screens(name):
    a, b = ((OUT / f"{kind}.{name}" if WINDOWS or kind == "sdl" else kept(f"{kind}.{name}")).read_bytes()
            for kind in NAMES)
    pixels = max(len(a), len(b)) // 4
    places = [k for k in range(0, len(a), 4) if a[k : k + 3] != b[k : k + 3]] if a != b else []
    print(f"screen {name}: {len(places)} of {pixels} pixels differ")
    if not WINDOWS:  # (where a pixel's middle is exactly between two of the picture's, either may be taken)
        row = 4 * int(run("windows", "window")[0].split()[1].split(",")[0])
        beside = [y + x for y in (-row, 0, row) for x in (-4, 0, 4)]
        places = [k for k in places if b[k : k + 3] not in [a[k + d : k + d + 3] for d in beside if k + d >= 0]]
        print(f"  {len(places)} of them are not the pixel beside it")
    return not places and len(a) == len(b)


def main():
    what = sys.argv[1:] or ["formats", "sound", "window"]
    OUT.mkdir(parents=True, exist_ok=True)
    good = True
    if "formats" in what:
        good &= compare("formats", *(run(kind, "formats") for kind in NAMES))
    if "sound" in what:
        good &= compare("sound", *(run(kind, "sound") for kind in NAMES))
    if "window" in what:
        size = "x".join(run("windows", "window")[0].split()[1].split(",")) + "x24" if not WINDOWS else None
        with game_lock.held("platform check"), virtual_screen.shown(size):
            if not WINDOWS:
                subprocess.run(["setxkbmap", os.environ.get("S3RE_KEYBOARD", "no")], check=True)
            texts = [run(kind, "window", str(OUT / kind)) for kind in NAMES]
        good &= compare("window", *texts)
        good &= all([compare_screens("640"), compare_screens("1024")])
    print("PLATFORM CHECK", "passed" if good else "FAILED")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
