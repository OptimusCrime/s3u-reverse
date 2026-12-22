"""Which object files of the Debug build use the real constructor or
destructor of a C++ virtual class (docs/virtual_classes_plan.md).

Only the files that define the class's members should. Any other file has a
C++ local, member or template instance of the class that is built and
destroyed by the compiler besides the explicit Construct() / Destroy() calls:
it must be msvc6::ObjectBytes<X> (the search for declarations by name misses
templates such as `Record temporary{}`).

Usage: python tools/ctor_refs.py [C++ class ...]   default: every class of
                                                   tools/class_data.py's CPP_CLASSES
"""

import ctypes
import glob
import os
import re
import sys

import class_data

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


NAME_ONLY = 0x1000  # UNDNAME_NAME_ONLY


def plain(name):
    """A C++ name as compared: no struct/class/enum keywords, leading :: or spaces."""
    name = re.sub(r"\b(struct|class|enum|union)\s", "", name)
    return re.sub(r"(?<![\w>])::", "", name).replace(" ", "")


def template_users(objects):
    """{plain class name: {file: kinds}} of all class templates' constructors
    and destructors, their names decoded by dbghelp."""
    undecorate = ctypes.WinDLL("dbghelp").UnDecorateSymbolName
    undecorate.argtypes = [ctypes.c_char_p, ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
    buffer = ctypes.create_string_buffer(4096)
    decoded, users = {}, {}
    for file, data in objects.items():
        for symbol in set(re.findall(rb"\?\?[01]\?\$[\w@?$]+", data)):
            if symbol not in decoded:
                length = undecorate(symbol, buffer, len(buffer), NAME_ONLY)
                text = buffer.value.decode("latin-1") if length else ""
                # "scope::Name<args>::Name<args>" or "...::~Name<args>": the class is what
                # comes before the last :: outside <>.
                depth, cut = 0, -1
                for i, c in enumerate(text):
                    depth += (c == "<") - (c == ">")
                    if depth == 0 and text.startswith("::", i):
                        cut = i
                decoded[symbol] = plain(text[:cut]) if cut > 0 else None
            if decoded[symbol]:
                users.setdefault(decoded[symbol], {}).setdefault(file, set()).add(symbol[2:3])
    return users


def main():
    names = sys.argv[1:] or sorted({cpp for cpp, _ in class_data.CPP_CLASSES.values()})
    objects = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "build/x86/src/s3re/s3re.dir/Debug/*.obj"))):
        with open(path, "rb") as f:
            objects[os.path.basename(path)] = f.read()
    if not objects:
        sys.exit("no objects: build the Debug configuration first")
    templates = template_users(objects)
    for name in names:
        if "<" in name:
            found = templates.get(plain(name), {})
            print(f"{name}: " + (", ".join(
                f"{file} ({'/'.join({b'0': 'constructor', b'1': 'destructor'}[k] for k in sorted(kinds))})"
                for file, kinds in found.items()) or "no object"))
            continue
        decorated = "@".join(reversed(name.strip(":").split("::"))).encode() + b"@@"
        users = {}
        for file, data in objects.items():
            kinds = {kind for kind in (b"0", b"1") if b"??" + kind + decorated in data}
            if kinds:
                users[file] = "/".join({b"0": "constructor", b"1": "destructor"}[k] for k in sorted(kinds))
        print(f"{name}: " + (", ".join(f"{file} ({what})" for file, what in users.items()) or "no object"))


if __name__ == "__main__":
    main()
