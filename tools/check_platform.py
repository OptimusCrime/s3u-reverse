"""The portable program's two platforms on Windows compared: Windows' own functions
(src/platform/platform_windows.cpp) and SDL (platform_sdl.cpp, locale_standard.cpp).

  python tools/check_platform.py [formats|sound|window]

Both do the same (src/platform/platform_check.cpp): real key presses and mouse movements,
pictures on the whole screen, the pointer, dates, numbers and the time zone; every line they
print must be the same. `window` takes the screen, the mouse and the keyboard for about 40
seconds (under the game lock) and sends nothing when its window is not in front.
Programs: python tools/build_clang.py --portable. Output: build/platform-check/.
"""

import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import game_lock  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build" / "platform-check"
NAMES = {"windows": "platform_check_windows.exe", "sdl": "platform_check.exe"}


def run(kind, *arguments):
    done = subprocess.run([ROOT / "build/portable/bin" / NAMES[kind], *arguments], capture_output=True, timeout=90)
    text = done.stdout.decode("utf-8", "replace").replace("\r", "")
    (OUT / f"{kind}-{arguments[0]}.txt").write_text(text, encoding="utf-8")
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


def compare(title, windows, sdl):
    windows, sdl = ([accepted(line) for line in lines] for lines in (windows, sdl))
    count = max(len(windows), len(sdl))
    different = 0
    for k in range(count):
        a = windows[k] if k < len(windows) else "(nothing)"
        b = sdl[k] if k < len(sdl) else "(nothing)"
        if a != b:
            different += 1
            print(f"  Windows  {a}\n  SDL      {b}")
    print(f"{title}: {count - different} of {count} lines the same")
    return different == 0


def compare_screens(name):
    a, b = ((OUT / f"{kind}.{name}").read_bytes() for kind in NAMES)
    pixels = max(len(a), len(b)) // 4
    different = sum(a[k : k + 3] != b[k : k + 3] for k in range(0, len(a), 4)) if a != b else 0
    print(f"screen {name}: {different} of {pixels} pixels differ")
    return different == 0 and len(a) == len(b)


def main():
    what = sys.argv[1:] or ["formats", "sound", "window"]
    OUT.mkdir(parents=True, exist_ok=True)
    good = True
    if "formats" in what:
        good &= compare("formats", *(run(kind, "formats") for kind in NAMES))
    if "sound" in what:
        good &= compare("sound", *(run(kind, "sound") for kind in NAMES))
    if "window" in what:
        with game_lock.held("platform check"):
            texts = [run(kind, "window", str(OUT / kind)) for kind in NAMES]
        good &= compare("window", *texts)
        good &= all([compare_screens("640"), compare_screens("1024")])
    print("PLATFORM CHECK", "passed" if good else "FAILED")
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
