"""Programs on a desktop of their own that is never shown (Windows): whatever window or message
box they open, the user doesn't see it and keeps the keyboard and the mouse."""

import ctypes
import os
import subprocess
from ctypes import wintypes

NAME = "s3re-checks"
GENERIC_ALL = 0x10000000
CREATE_UNICODE_ENVIRONMENT = 0x400
STILL_RUNNING = 0x102  # WAIT_TIMEOUT


class StartupInfo(ctypes.Structure):
    _fields_ = [("cb", wintypes.DWORD), ("reserved", wintypes.LPWSTR), ("desktop", wintypes.LPWSTR),
                ("title", wintypes.LPWSTR), ("place_and_size", wintypes.DWORD * 7), ("flags", wintypes.DWORD),
                ("show", wintypes.WORD), ("reserved_size", wintypes.WORD), ("reserved_bytes", ctypes.c_void_p),
                ("handles", wintypes.HANDLE * 3)]


class ProcessInformation(ctypes.Structure):
    _fields_ = [("process", wintypes.HANDLE), ("thread", wintypes.HANDLE), ("process_id", wintypes.DWORD),
                ("thread_id", wintypes.DWORD)]


class Program:
    """Started when made; the programs it starts are on the hidden desktop too."""

    def __init__(self, command, environment=None):
        self.kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        user = ctypes.WinDLL("user32", use_last_error=True)
        user.CreateDesktopW.restype = wintypes.HANDLE
        # (kept until this program ends: the desktop is gone with its last handle)
        self.desktop = user.CreateDesktopW(NAME, None, None, 0, GENERIC_ALL, None)
        if not self.desktop:
            raise ctypes.WinError(ctypes.get_last_error())
        start = StartupInfo(cb=ctypes.sizeof(StartupInfo), desktop="WinSta0\\" + NAME)
        variables = environment if environment is not None else os.environ
        block = ctypes.create_unicode_buffer("".join(f"{k}={v}\0" for k, v in sorted(variables.items())) + "\0")
        self.information = ProcessInformation()
        if not self.kernel.CreateProcessW(None, ctypes.create_unicode_buffer(subprocess.list2cmdline(command)), None,
                                          None, False, CREATE_UNICODE_ENVIRONMENT, block, None, ctypes.byref(start),
                                          ctypes.byref(self.information)):
            raise ctypes.WinError(ctypes.get_last_error())

    def wait(self, seconds):
        """The exit code; None if it still runs after so many seconds."""
        process = wintypes.HANDLE(self.information.process)
        if self.kernel.WaitForSingleObject(process, int(seconds * 1000)) == STILL_RUNNING:
            return None
        code = wintypes.DWORD()
        self.kernel.GetExitCodeProcess(process, ctypes.byref(code))
        return code.value
