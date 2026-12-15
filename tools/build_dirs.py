"""Where a build's binaries are: `--build Debug` / `Release` is
build/x86/bin/<config>; `--build x86-direct/Release` is
build/x86-direct/bin/Release (the direct-call build of standalone stage 3,
game/call.h; CMake preset x86-direct)."""

import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def bin_dir(build):
    preset, _, config = build.rpartition("/")
    return os.path.join(ROOT, "build", preset or "x86", "bin", config)


def original_bin_dir(build):
    """Where runs of the original (--original) come from: the direct build
    has no hooks and can't run inside S3.EXE, so it is the normal build of
    the same configuration there."""
    preset, _, config = build.rpartition("/")
    return os.path.join(ROOT, "build", "x86" if preset.startswith("x86-direct") else preset or "x86", "bin", config)


def launchers(build):
    """((launcher, folder) of our runs, (launcher, folder) of the original's)."""
    return tuple((os.path.join(folder, "s3re_launcher.exe"), folder)
                 for folder in (bin_dir(build), original_bin_dir(build)))
