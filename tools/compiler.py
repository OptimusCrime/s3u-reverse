"""Where Visual Studio's compiler, clang and their environment are (for the other tools)."""

import subprocess

STUDIO = r"C:\Program Files\Microsoft Visual Studio\18\Community"
VCVARS = STUDIO + r"\VC\Auxiliary\Build\vcvars64.bat"
CLANG = STUDIO + r"\VC\Tools\Llvm\bin\clang-cl.exe"


def environment():
    """The environment variables a build needs (what vcvars64.bat sets)."""
    text = subprocess.run(f'"{VCVARS}" >nul && set', shell=True, capture_output=True, text=True, check=True).stdout
    return dict(line.split("=", 1) for line in text.splitlines() if "=" in line)
