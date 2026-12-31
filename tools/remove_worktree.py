"""Remove a parallel-agent worktree without touching the game files.

A worktree's `Settlers3Ultimate` is a junction to the main checkout's game
folder (docs/tools/game_lock.md). `git worktree remove` deletes ignored
files and follows the junction, which empties the main checkout's game
folder (happened 2026-11-10 and 2026-11-28). This script removes the
junction itself first, checks that it is gone and that the main
checkout's S3.EXE is still there, and only then calls `git worktree
remove` (never with --force).

Usage: python tools/remove_worktree.py <worktree path> [...]
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAIN_EXE = os.path.join(ROOT, "Settlers3Ultimate", "S3.EXE")


def is_link(path):
    # os.path.islink is False for junctions on Windows; isjunction (3.12+)
    # or the reparse-point attribute tells.
    if hasattr(os.path, "isjunction") and os.path.isjunction(path):
        return True
    try:
        attrs = os.lstat(path).st_file_attributes
    except (OSError, AttributeError):
        return os.path.islink(path)
    return bool(attrs & 0x400)  # FILE_ATTRIBUTE_REPARSE_POINT


def folder_links(folder):
    """Every link to a folder below `folder`, without following any."""
    for path, names, _ in os.walk(folder):
        for name in list(names):
            full = os.path.join(path, name)
            if is_link(full):
                names.remove(name)
                yield full


def remove(worktree):
    worktree = os.path.abspath(worktree)
    if os.path.normcase(worktree) == os.path.normcase(ROOT):
        sys.exit("refusing to remove the main checkout")
    game = os.path.join(worktree, "Settlers3Ultimate")
    if os.path.lexists(game):
        if not is_link(game):
            sys.exit(f"{game} is a real folder, not a junction: remove it by hand")
        os.rmdir(game)  # removes only the link of a junction
        if os.path.lexists(game):
            sys.exit(f"could not remove the junction {game}; nothing else done")
    # Also the links check_lobby.py makes (build/game-links): nothing may lead out of the worktree any more.
    for link in list(folder_links(worktree)):
        os.rmdir(link)
    left = list(folder_links(worktree))
    if left:
        sys.exit(f"could not remove the links {left}; stopping before git worktree remove")
    if not os.path.exists(MAIN_EXE):
        sys.exit(f"{MAIN_EXE} is missing; stopping before git worktree remove")
    subprocess.run(["git", "-C", ROOT, "worktree", "remove", worktree], check=True)
    if not os.path.exists(MAIN_EXE):
        sys.exit(f"{MAIN_EXE} disappeared during git worktree remove!")
    print(f"removed {worktree}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for path in sys.argv[1:]:
        remove(path)
