"""Where a build's binaries are: `--build Debug` / `Release` is
build/x86/bin/<config>; `--build x86-direct/Release` is
build/x86-direct/bin/Release (the direct-call build of standalone stage 3,
game/call.h; CMake preset x86-direct)."""

import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def bin_dir(build):
    preset, _, config = build.rpartition("/")
    return os.path.join(ROOT, "build", preset or "x86", "bin", config)
