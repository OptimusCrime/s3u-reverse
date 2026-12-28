#!/usr/bin/env python3
"""Makes the application for macOS (docs/portable_plan.md, "macOS").

    python3 tools/mac_app.py [--output FOLDER] [--no-build]

Builds the program (preset macos) and packs it as "Settlers 3.app" into FOLDER (default:
build/macos). It needs nothing else of this checkout and can be moved, but the game is not in it: the
application asks for the folder of the user's own installation at its first start. Its settings and log
are in ~/Library/Application Support/Settlers 3.

The icon comes from the installation in Settlers3Ultimate/, when there is one: GOG's, as the
original's (S3GOLD.ICO, S3.EXE) have only 32x32 pixels. It isn't ours, so don't pass such an application on (nor is it signed for that: only for this Mac).
"""

import argparse
import datetime
import glob
import os
import plistlib
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NAME = "Settlers 3"
IDENTIFIER = "org.s3re.settlers3"


def run(*command):
    subprocess.run(command, check=True, stdin=subprocess.DEVNULL)


def output_of(*command):
    return subprocess.run(command, check=True, capture_output=True, text=True).stdout


def width_of(picture):
    result = subprocess.run(["sips", "-g", "pixelWidth", picture], capture_output=True, text=True)
    words = result.stdout.split()
    return int(words[-1]) if words and words[-1].isdigit() else 0


def make_icon(target):
    """The game's icon in the installation as an .icns file; False: there is none."""
    game = os.environ.get("S3RE_GAME_DIR") or os.path.join(ROOT, "Settlers3Ultimate")
    icons = [path for path in glob.glob(os.path.join(game, "goggame-*.ico")) if width_of(path) > 0]
    if not icons:
        return False
    with tempfile.TemporaryDirectory(prefix="s3re-icon-") as work:
        folder = os.path.join(work, "game.iconset")
        os.mkdir(folder)
        for size in (16, 32, 128, 256, 512):
            for times, ending in ((1, ""), (2, "@2x")):
                pixels = str(size * times)
                subprocess.run(["sips", "-s", "format", "png", "-z", pixels, pixels, icons[0], "--out",
                                os.path.join(folder, f"icon_{size}x{size}{ending}.png")],
                               check=True, capture_output=True)
        run("iconutil", "-c", "icns", folder, "-o", target)
    return True


def oldest_system(program):
    """The macOS version the program was built for."""
    lines = output_of("otool", "-l", program).splitlines()
    return next(line.split()[1] for line in lines if line.split()[:1] == ["minos"])


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--output", default=os.path.join(ROOT, "build", "macos"))
    parser.add_argument("--no-build", action="store_true", help="pack the program as it is")
    args = parser.parse_args()
    if sys.platform != "darwin":
        sys.exit("mac_app: this needs macOS")
    os.chdir(ROOT)
    if not args.no_build:
        run("cmake", "--preset", "macos", "--log-level=WARNING")
        run("cmake", "--build", "--preset", "macos", "--target", "s3re")
    program = os.path.join(ROOT, "build", "macos", "bin", "s3re")
    foreign = [line.split()[0] for line in output_of("otool", "-L", program).splitlines()[1:]
               if not line.strip().startswith(("/usr/lib/", "/System/"))]
    if foreign:
        sys.exit(f"mac_app: the program needs libraries other Macs don't have: {', '.join(foreign)}")

    app = os.path.join(os.path.abspath(args.output), NAME + ".app")
    os.makedirs(args.output, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".s3re-app-", dir=args.output) as work:  # (complete, or not at all)
        new = os.path.join(work, NAME + ".app")
        resources = os.path.join(new, "Contents", "Resources")
        os.makedirs(resources)
        os.mkdir(os.path.join(new, "Contents", "MacOS"))
        shutil.copy(program, os.path.join(new, "Contents", "MacOS", "s3re"))
        for name in ("LICENSE", "THIRD_PARTY_NOTICES.md"):
            shutil.copy(name, resources)
        information = {
            "CFBundleIdentifier": IDENTIFIER, "CFBundleName": NAME, "CFBundleDisplayName": NAME,
            "CFBundleExecutable": "s3re", "CFBundlePackageType": "APPL", "CFBundleInfoDictionaryVersion": "6.0",
            "CFBundleShortVersionString": "0.1", "CFBundleVersion": datetime.date.today().strftime("%Y.%m.%d"),
            "LSMinimumSystemVersion": oldest_system(program),
            "LSApplicationCategoryType": "public.app-category.strategy-games",
            "NSHighResolutionCapable": True,
            **{f"NS{folder}FolderUsageDescription": "The game reads its files from the folder you chose."
               for folder in ("Documents", "Downloads", "Desktop")},
            "NSRemovableVolumesUsageDescription": "The game reads its files from the folder you chose.",
            "NSLocalNetworkUsageDescription": "For games with other players in your network."}
        if make_icon(os.path.join(resources, "game.icns")):
            information["CFBundleIconFile"] = "game"
        else:
            print("mac_app: no icon (no installation in Settlers3Ultimate/)")
        with open(os.path.join(new, "Contents", "Info.plist"), "wb") as f:
            plistlib.dump(information, f)
        run("codesign", "--force", "--sign", "-", new)
        run("codesign", "--verify", "--strict", new)
        if os.path.exists(app):
            shutil.rmtree(app)
        os.rename(new, app)
    print(app)


if __name__ == "__main__":
    main()
