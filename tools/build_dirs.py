"""Where a build's binaries are: `--build x64/Release` is build/x64/bin/Release (the program with Windows'
own functions; also what `Release` alone means), `--build x64-clang-undefined/` one of tools/build_clang.py's.
S3.EXE itself is run by the launcher and DLL kept in evidence/programs (tools/evidence.py), whose sources
ended with the 32-bit build (docs/cleanup_plan.md, step 5)."""

import glob
import os
import re
import shutil
import threading
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _local(path):
    """A path git wrote on Windows, as this system spells it (WSL: C:/ is /mnt/c/)."""
    if sys.platform == "win32":
        return path
    return re.sub(r"^([A-Za-z]):", lambda m: "/mnt/" + m[1].lower(), path)


def main_checkout():
    """The checkout this worktree belongs to (itself, when it is no worktree). Read from
    the .git file, because git inside WSL doesn't know the Windows path in it."""
    link = os.path.join(ROOT, ".git")
    if os.path.isdir(link):
        return ROOT
    with open(link, encoding="utf-8") as f:
        folder = _local(f.read().split(":", 1)[1].strip())
    return folder.split("/.git/")[0]


def checkouts():
    """This checkout, the main one and its other worktrees."""
    main = main_checkout()
    found = [ROOT, main]
    for link in sorted(glob.glob(os.path.join(main, ".git", "worktrees", "*", "gitdir"))):
        with open(link, encoding="utf-8") as f:
            found.append(os.path.dirname(_local(f.read().strip())))
    return [path for path in dict.fromkeys(map(os.path.normpath, found)) if os.path.isdir(path)]


def bin_dir(build):
    """The folder of our program, with the launcher in it."""
    preset, _, config = build.rpartition("/")
    folder = os.path.normpath(os.path.join(ROOT, "build", preset or "x64", "bin", config))
    if os.path.isdir(folder):
        _keep_copy(folder, "s3re_launcher.exe")
    return folder


def original_bin_dir(_build=None):
    """Where runs of the original come from (--original): a copy, because the runs write beside the programs."""
    folder = os.path.join(ROOT, "build", "original")
    os.makedirs(folder, exist_ok=True)
    for name in ("s3re_launcher.exe", "s3re.dll", "s3re.map"):
        _keep_copy(folder, name)
    return folder


def _keep_copy(folder, name):
    source, target = os.path.join(main_checkout(), "evidence", "programs", name), os.path.join(folder, name)
    if os.path.exists(source) and (not os.path.exists(target) or os.path.getmtime(target) != os.path.getmtime(source)):
            # Several runs may want it at once: each makes a copy of its own and the first one stays.
        part = f"{target}.{os.getpid()}-{threading.get_ident()}"
        shutil.copy2(source, part)
        try:
            os.replace(part, target)
        except PermissionError:  # (Windows: another run has it open already)
            os.remove(part)
            if not os.path.exists(target):
                raise


def launchers(build):
    """((launcher, folder) of our runs, (launcher, folder) of the original's)."""
    return tuple((os.path.join(folder, "s3re_launcher.exe"), folder)
                 for folder in (bin_dir(build), original_bin_dir(build)))
