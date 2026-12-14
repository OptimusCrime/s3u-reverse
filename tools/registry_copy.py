#!/usr/bin/env python3
"""Registry setups for whole-game checks, in a copy of the game's key.

The game's key HKLM\\SOFTWARE\\WOW6432Node\\BlueByte\\Siedler3 can't be
written without administrator rights (and S3.EXE reads it directly, not
through the user's VirtualStore copy). So the check works on a copy:
`--fault registry-copy` (src/s3re/tooling/fault_inject.cpp) makes the
game's RegOpenKeyExA / RegCreateKeyExA open
HKCU\\Software\\s3re-registry-copy\\BlueByte\\Siedler3... in place of
HKLM\\SOFTWARE\\BlueByte\\Siedler3..., and this module makes that copy
(HKLM's tree, then the presets' values on top) and removes it again.

    python tools/registry_copy.py show          (the copy; serial values hidden)
    python tools/registry_copy.py make PRESET[,PRESET...]
    python tools/registry_copy.py remove

check_scripted.py --registry-setup PRESET[,...] makes the copy before each
run (the game may change it: the patch preset's keys are deleted by the
game) and removes it afterwards; pass `--fault registry-copy` (with any
other kinds) to the launcher.

Presets (the value names are the game's, re/functions.csv RunPatches /
DeleteDonePatchKeys / GameConfig::ReadSettings):
  patches   "Index Server" gets one value name (GameConfig::ReadSettings
            reads the names: GetValueCount, GetValueInfo, EnumValue); the
            Patches key says a patch is being installed (InPatch 1, KeyName
            "5") whose PatchId / Version do not match, so RunPatches asks
            (MB_YESNO; answer IDNO with --fault box-no) and then
            DeleteDonePatchKeys marks and deletes the sub keys 5 and 6
            (their files do not exist: DeleteFileA fails harmlessly); sub
            key 7 is installed already and stays.
  gdi-mouse-off  General\\GDIMouse = 0: the software (overlay) mouse cursor
            is tried (CDrawer::InitSurfaces, Dirk::CMouseSurface).
  no-alpha  General\\NoAlpha = 1, which (GameConfig::ReadSettings) clears
            the config bytes +0x5a, +0x5b, +0x5d: a flipping primary
            (CPrimaryFlipSurface) and the alpha shadow method.
"""

import sys
import winreg

ROOT_KEY = winreg.HKEY_CURRENT_USER
COPY_TOP = r"Software\s3re-registry-copy"
BASE = COPY_TOP + r"\BlueByte\Siedler3"
SOURCE = r"SOFTWARE\WOW6432Node\BlueByte\Siedler3"

# preset -> {relative key path: {value name: (type, data)}}
PRESETS = {
    "patches": {
        r"1.0\Index Server": {"s3re.invalid:3344": (winreg.REG_SZ, "")},
        r"1.0\Patches": {"InPatch": (winreg.REG_DWORD, 1), "KeyName": (winreg.REG_SZ, "5")},
        r"1.0\Patches\5": {"FileName": (winreg.REG_SZ, "s3re-no-such-patch.exe"), "Installed": (winreg.REG_DWORD, 0),
                           "PatchId": (winreg.REG_DWORD, 1), "Version": (winreg.REG_DWORD, 1)},
        r"1.0\Patches\6": {"FileName": (winreg.REG_SZ, "s3re-no-such-file.txt"), "Installed": (winreg.REG_DWORD, 0),
                           "PatchId": (winreg.REG_DWORD, 1), "Version": (winreg.REG_DWORD, 1)},
        r"1.0\Patches\7": {"FileName": (winreg.REG_SZ, "s3re-no-such-file.txt"), "Installed": (winreg.REG_DWORD, 1),
                           "PatchId": (winreg.REG_DWORD, 1), "Version": (winreg.REG_DWORD, 1)},
    },
    "gdi-mouse-off": {
        r"1.0\General": {"GDIMouse": (winreg.REG_DWORD, 0)},
    },
    "no-alpha": {
        r"1.0\General": {"NoAlpha": (winreg.REG_DWORD, 1)},
    },
}


def _read(path, root=ROOT_KEY, base=BASE):
    """(values, {sub key name: subtree}) of base\\path, or None if missing."""
    try:
        key = winreg.OpenKey(root, base + ("\\" + path if path else ""))
    except FileNotFoundError:
        return None
    with key:
        values = {}
        i = 0
        while True:
            try:
                name, data, kind = winreg.EnumValue(key, i)
            except OSError:
                break
            values[name] = (kind, data)
            i += 1
        subs = []
        i = 0
        while True:
            try:
                subs.append(winreg.EnumKey(key, i))
            except OSError:
                break
            i += 1
    return values, {s: _read((path + "\\" if path else "") + s, root, base) for s in subs}


def save():
    return _read("")


def make(presets):
    """The copy: HKLM's tree, then the presets' values."""
    remove()
    _write("", _read("", winreg.HKEY_LOCAL_MACHINE, SOURCE) or ({}, {}))
    for preset in presets:
        apply(preset)


def remove():
    _delete("")
    for top in (COPY_TOP + r"\BlueByte", COPY_TOP):
        try:
            winreg.DeleteKey(ROOT_KEY, top)
        except OSError:
            pass


def _delete(path):
    full = BASE + ("\\" + path if path else "")
    try:
        key = winreg.OpenKey(ROOT_KEY, full)
    except FileNotFoundError:
        return
    with key:
        subs = []
        i = 0
        while True:
            try:
                subs.append(winreg.EnumKey(key, i))
            except OSError:
                break
            i += 1
    for s in subs:
        _delete((path + "\\" if path else "") + s)
    winreg.DeleteKey(ROOT_KEY, full)


def _write(path, tree):
    values, subs = tree
    with winreg.CreateKey(ROOT_KEY, BASE + ("\\" + path if path else "")) as key:
        for name, (kind, data) in values.items():
            winreg.SetValueEx(key, name, 0, kind, data)
    for s, sub in subs.items():
        _write((path + "\\" if path else "") + s, sub)


def apply(preset):
    for path, values in PRESETS[preset].items():
        with winreg.CreateKey(ROOT_KEY, BASE + "\\" + path) as key:
            for name, (kind, data) in values.items():
                winreg.SetValueEx(key, name, 0, kind, data)


def _show(tree, path="", depth=0):
    values, subs = tree
    print("  " * depth + (path or BASE))
    for name, (kind, data) in values.items():
        shown = data if kind == winreg.REG_DWORD else ("<%d bytes>" % len(data) if isinstance(data, bytes)
                                                       else ("<text>" if name.lower().endswith("number") else data))
        print("  " * depth + f"  {name} = {shown}")
    for s, sub in subs.items():
        _show(sub, s, depth + 1)


def main():
    if len(sys.argv) >= 2 and sys.argv[1] == "show":
        tree = save()
        if tree is None:
            print("no copy")
        else:
            _show(tree)
        return 0
    if len(sys.argv) == 3 and sys.argv[1] == "make" and all(p in PRESETS for p in sys.argv[2].split(",")):
        make(sys.argv[2].split(","))
        return 0
    if len(sys.argv) == 2 and sys.argv[1] == "remove":
        remove()
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
