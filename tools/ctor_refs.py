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

import glob
import os
import re
import sys

import class_data

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    names = sys.argv[1:] or sorted({cpp for cpp, _ in class_data.CPP_CLASSES.values()})
    objects = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "build/x86/src/s3re/s3re.dir/Debug/*.obj"))):
        with open(path, "rb") as f:
            objects[os.path.basename(path)] = f.read()
    if not objects:
        sys.exit("no objects: build the Debug configuration first")
    for name in names:
        decorated = "@".join(reversed(name.strip(":").split("::"))).encode() + b"@@"
        users = {}
        for file, data in objects.items():
            kinds = {kind for kind in (b"0", b"1") if b"??" + kind + decorated in data}
            if kinds:
                users[file] = "/".join({b"0": "constructor", b"1": "destructor"}[k] for k in sorted(kinds))
        print(f"{name}: " + (", ".join(f"{file} ({what})" for file, what in users.items()) or "no object"))


if __name__ == "__main__":
    main()
