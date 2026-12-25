"""Where a build's binaries are: `--build Debug` / `Release` is
build/x86/bin/<config>; `--build x86-direct/Release` is
build/x86-direct/bin/Release (the direct-call build of standalone stage 3,
game/call.h; CMake preset x86-direct); `--build x64/Release` is the 64-bit
one (docs/64bit_plan.md), `--build x64-clang-undefined/` one of tools/build_clang.py's."""

import os
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def bin_dir(build):
    folder = _folder(build)
    if build.startswith("x64"):
        _provide_launcher(build, folder)
    return folder


def _folder(build):
    preset, _, config = build.rpartition("/")
    return os.path.normpath(os.path.join(ROOT, "build", preset or "x86", "bin", config))


def original_bin_dir(build):
    """Where runs of the original (--original) come from: the direct build
    has no hooks and can't run inside S3.EXE, so it is the normal build of
    the same configuration there."""
    preset, _, config = build.rpartition("/")
    own_only = preset.startswith(("x86-direct", "x64"))
    return os.path.join(ROOT, "build", "x86" if own_only else preset or "x86", "bin", config or "Release")


def _provide_launcher(build, folder):
    """The launcher is a 32-bit program (it also starts S3.EXE); a 64-bit
    build has none of its own, so the normal build's is copied next to it."""
    source = os.path.join(original_bin_dir(build), "s3re_launcher.exe")
    target = os.path.join(folder, "s3re_launcher.exe")
    if os.path.exists(source) and os.path.isdir(folder) and (
            not os.path.exists(target) or os.path.getmtime(target) < os.path.getmtime(source)):
        shutil.copy2(source, target)


def launchers(build):
    """((launcher, folder) of our runs, (launcher, folder) of the original's)."""
    return tuple((os.path.join(folder, "s3re_launcher.exe"), folder)
                 for folder in (bin_dir(build), original_bin_dir(build)))
