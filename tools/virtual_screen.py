"""A screen of its own for runs of the portable program on Linux (docs/portable_plan.md).

    with virtual_screen.shown():
        subprocess.run([launcher, ...])

    python3 tools/virtual_screen.py COMMAND [ARGUMENTS]

Starts Xvfb, an X server that draws into memory, so nothing appears on the user's screen
and no game lock is needed (game_lock.held does nothing there). SDL is told to use it, and
to play sound to nowhere, at the usual pace. Does nothing on Windows, or where
S3RE_SCREEN=real asks for the screen there is.

macOS has no Xvfb: there SDL draws into memory itself (its "dummy" driver), without real
keys and pointer; the input scripts don't need them.
"""

import contextlib
import ctypes
import os
import signal
import subprocess
import sys

SIZE = "1280x1024x24"  # (the largest resolution of the game is 1024 x 768)

SOCKETS = "/tmp/.X11-unix"


def _provide_socket_folder():
    """WSL mounts the folder of the X servers' sockets read-only (for its own server). Then
    this process and its children get an empty one of their own, in a mount namespace."""
    if not os.path.isdir(SOCKETS) or os.access(SOCKETS, os.W_OK):
        return
    user, group = os.getuid(), os.getgid()
    os.unshare(os.CLONE_NEWUSER | os.CLONE_NEWNS)
    for name, text in (("setgroups", "deny"), ("uid_map", f"{user} {user} 1"), ("gid_map", f"{group} {group} 1")):
        with open(f"/proc/self/{name}", "w") as f:
            f.write(text)
    libc = ctypes.CDLL(None, use_errno=True)
    if libc.mount(b"none", SOCKETS.encode(), b"tmpfs", 0, b"mode=1777") != 0:
        raise OSError(ctypes.get_errno(), "no folder for Xvfb's socket")


def _end_with_parent():
    set_parent_death_signal = 1  # PR_SET_PDEATHSIG: also when this program is killed
    ctypes.CDLL(None).prctl(set_parent_death_signal, signal.SIGTERM)


@contextlib.contextmanager
def _environment(values):
    """These environment variables for the duration of the block."""
    before = {name: os.environ.get(name) for name in values}
    os.environ.update(values)
    try:
        yield
    finally:
        for name, value in before.items():
            if value is None:
                os.environ.pop(name, None)
            else:
                os.environ[name] = value


@contextlib.contextmanager
def shown(size=SIZE):
    if sys.platform == "win32" or os.environ.get("S3RE_SCREEN") == "real":
        yield None
        return
    if sys.platform == "darwin":
        with _environment({"SDL_VIDEO_DRIVER": "dummy", "SDL_AUDIO_DRIVER": os.environ.get("SDL_AUDIO_DRIVER", "dummy")}):
            yield None
        return
    _provide_socket_folder()
    read, write = os.pipe()
    server = subprocess.Popen(["Xvfb", "-displayfd", str(write), "-screen", "0", size, "-nolisten", "tcp", "-noreset"],
                              pass_fds=[write], preexec_fn=_end_with_parent, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(write)
    try:
        with os.fdopen(read) as answer:
            number = answer.readline().strip()  # (empty: it ended without starting)
        if not number:
            raise RuntimeError("Xvfb did not start")
        with _environment({"DISPLAY": ":" + number, "SDL_VIDEO_DRIVER": "x11",
                           "SDL_AUDIO_DRIVER": os.environ.get("SDL_AUDIO_DRIVER", "dummy")}):
            yield ":" + number
    finally:
        server.terminate()
        server.wait()


if __name__ == "__main__":
    with shown():
        code = subprocess.run(sys.argv[1:]).returncode
    sys.exit(code)
