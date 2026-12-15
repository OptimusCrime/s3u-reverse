"""The methods of the game's classes (standalone stage 4).

Our replacement of a member function is a free function (it is what the hook
jumps to):

    std::uint32_t __fastcall CGameData_TileSlope(CGameData* world, void*, std::uint32_t x, std::uint32_t y)

This generates a method for each one, so that game code calls it as C++:

    world->TileSlope(x, y)

For each class in CLASSES:
- the method declarations inside its struct (between the generated-methods
  markers, which are added by hand with a new class);
- a header with the functions' declarations and the methods, each an
  S3RE_CALL of the function. That is the one place with its original
  address: the injected build calls it there (hooks, callee stubs and the
  emulator see the same call as before), the direct build calls our
  function. The struct's header includes it at its end (layout.h: through
  game/world.h).

Functions without a method (constructors that return through another type,
parameters of types not listed in TYPES, functions with several addresses
or wrapped by tooling) are listed by `skipped`.

Usage: python tools/class_methods.py gen|check|skipped   (check: part of
`inventory.py check`)
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SOURCES = os.path.join(ROOT, "src", "s3re")


class Class:
    def __init__(self, name, prefix, namespace, header, methods):
        self.name = name            # the struct
        self.prefix = prefix        # of its functions' names
        self.namespace = namespace  # the struct's
        self.header = header        # with the struct (and the markers)
        self.methods = methods      # the generated header


CLASSES = [
    Class("CGameData", "CGameData", "s3re::game", "game/layout.h", "game/world_methods.h"),
    Class("MapEffectTable", "MapEffects", "s3re::game::layout", "game/layout.h",
          "game/environment/map_effects_methods.h"),
    Class("GameSettings", "GameSettings", "s3re::game", "game/ui/game_settings_layout.h",
          "game/ui/game_settings_methods.h"),
    Class("CMapFile", "CMapFile", "s3re::game::fileformats", "game/fileformats/map_file.h",
          "game/fileformats/map_file_methods.h"),
    Class("CMapFileStream", "CMapFileStream", "s3re::game::fileformats", "game/fileformats/map_file.h",
          "game/fileformats/map_file_stream_methods.h"),
    Class("MenuSharedData", "CMenuSharedData", "s3re::game", "game/net/menu_shared_layout.h",
          "game/net/menu_shared_methods.h"),
    Class("CDrawer", "CDrawer", "s3re::game", "game/graphics/drawer_layout.h", "game/graphics/drawer_methods.h"),
    Class("CLogicThread", "CLogicThread", "s3re::game", "game/logic/logic_thread_layout.h",
          "game/logic/logic_thread_methods.h"),
    Class("String", "String", "s3re::msvc6", "msvc6/string.h", "msvc6/string_methods.h"),
    Class("WString", "WString", "s3re::msvc6", "msvc6/wstring.h", "msvc6/wstring_methods.h"),
]
# Types of parameters besides the standard ones, with their full names; a new
# one also goes into game/class_types.h.
TYPES = {"String": "msvc6::String", "WString": "msvc6::WString", "CMapFile": "fileformats::CMapFile",
         "VectorBase": "watcom::VectorBase", "TerrainGrid": "TerrainGrid", "MapEffect": "layout::MapEffect",
         "CGameData": "CGameData", "DrawDataView": "DrawDataView", "U": "std::uint32_t"}
BEGIN = "    // <generated methods: python tools/class_methods.py gen>\n"
END = "    // </generated methods>\n"

DEFINITION = re.compile(r"^([\w:]+[\w:\s\*&]*?)\s*__fastcall\s+(\w+)\(([^;{}]*?)\)\s*\{", re.M)
HOOK = re.compile(r"\bS3RE_HOOK(?:_UNVERIFIED)?\(\s*(0x[0-9a-fA-F]+)\s*,([^;]*?)\)\s*;", re.S)
# Constructors and destructors stay functions.
RESERVED = {"Construct", "Destroy", "EmptyHighByteAllocator"}
# Methods with another name than their function's (windows.h has a macro CompareString).
RENAMED = {"CompareString": "Compare"}


def parameter(text, index):
    """(type, name) of one parameter; an unnamed one gets the name in its comment, or argN."""
    comment = re.search(r"/\*\s*(\w+)\s*\*/", text)
    text = " ".join(re.sub(r"/\*.*?\*/", " ", text).split())
    match = re.fullmatch(r"(.*[\*&\s])(\w+)", text)
    if match and match[1].strip() not in ("const", "unsigned", "signed", "struct", "enum"):
        return match[1].strip(), match[2]
    return text, comment[1] if comment else f"arg{index}"


def registrations():
    """({function: {address}}, {function: (return type, [parameter], file)}) of all sources."""
    addresses, definitions = {}, {}
    for folder, _, names in os.walk(SOURCES):
        for file in sorted(names):
            if not file.endswith(".cpp"):
                continue
            with open(os.path.join(folder, file), encoding="utf-8", errors="replace") as f:
                text = f.read()
            for match in HOOK.finditer(text):
                for name in set(re.findall(r"\w+", match[2])):
                    addresses.setdefault(name, set()).add(int(match[1], 16))
            for match in DEFINITION.finditer(text):
                definitions.setdefault(match[2], (" ".join(match[1].split()), match[3].split(","), file))
    return addresses, definitions


def full_type(text):
    """The type with its full name, or None for one we don't know."""
    match = re.fullmatch(r"(const )?([\w:]+?)(( ?\*)*)", text)
    if not match:
        return None
    base = match[2]
    if not base.startswith("std::") and base not in ("void", "char", "bool", "float", "double", "int"):
        base = TYPES.get(base.split("::")[-1])
        if base is None or (not match[3] and base != "std::uint32_t"):
            return None
    return (match[1] or "") + base + match[3].replace(" ", "")


def methods(cls, sources):
    """([(name, address, return type, [(type, name)])] by name, [skipped function])"""
    addresses, definitions = sources
    rows, skipped = [], []
    for function, (returns, parameters, _) in sorted(definitions.items()):
        if not function.startswith(cls.prefix + "_") or len(parameters) < 2:
            continue
        kinds = [parameter(p, k) for k, p in enumerate(parameters)]
        if kinds[0][0].split("::")[-1] not in (f"{cls.name}*", f"const {cls.name}*"):
            continue
        if not kinds[1][0].startswith("void*"):
            continue
        name = function[len(cls.prefix) + 1:]
        types = [full_type(t) for t, _ in kinds[2:]]
        if name in RESERVED or len(addresses.get(function, ())) != 1 or None in types or full_type(returns) is None:
            skipped.append(function)
            continue
        names = [n for _, n in kinds[2:]]
        rows.append((name, next(iter(addresses[function])), full_type(returns), list(zip(types, names)),
                     "const " if kinds[0][0].startswith("const ") else ""))
    return rows, skipped


def generated():
    """{path: text} of every header with generated parts."""
    files = {}
    sources = registrations()
    for cls in CLASSES:
        rows, _ = methods(cls, sources)
        # Where the replacements are: only msvc6's are not in s3re::game.
        functions = cls.namespace if cls.namespace == "s3re::msvc6" else "s3re::game"
        struct_type = cls.namespace[len("s3re::game::"):] + "::" + cls.name if cls.namespace.startswith(
            "s3re::game::") else cls.name
        named = lambda ps: ", ".join(f"{t} {n}" for t, n in ps)
        path = os.path.join(SOURCES, cls.header)
        if path not in files:
            with open(path, encoding="utf-8") as f:
                files[path] = f.read()
        text = files[path]
        struct = re.search(rf"^struct {cls.name}\b[^;]*?\{{", text, re.M).end()
        begin = text.index(BEGIN, struct) + len(BEGIN)
        end = text.index(END, begin)
        members = "".join(f"    {r} {RENAMED.get(n, n)}({named(ps)}){' const' if c else ''};\n" for n, _, r, ps, c in rows)
        files[path] = text[:begin] + members + text[end:]
        out = ["#pragma once", "",
               f"// The methods of {cls.name}: generated by `python tools/class_methods.py gen`",
               "// (what and why: there). Do not edit.", "",
               '#include "game/call.h"', f'#include "{cls.header}"', "",
               "#include <cstdint>", "", f"namespace {functions} {{", ""]
        for name, _, returns, ps, const in rows:
            arguments = "".join(f", {t} {n}" for t, n in ps)
            out.append(f"{returns} __fastcall {cls.prefix}_{name}({const}{struct_type}* self, void* edx{arguments});")
        out.append("")
        if functions != cls.namespace:
            out += [f"}}  // namespace {functions}", "", f"namespace {cls.namespace} {{", ""]
        for name, address, returns, ps, const in rows:
            arguments = "".join(f", {n}" for _, n in ps)
            out += [f"__forceinline {returns} {cls.name}::{RENAMED.get(name, name)}({named(ps)}){' const' if const else ''} {{",
                    f"    return S3RE_CALL(0x{address:08x}, {cls.prefix}_{name})(this, nullptr{arguments});", "}"]
        files[os.path.join(SOURCES, cls.methods)] = "\n".join(out + ["", f"}}  // namespace {cls.namespace}", ""])
    return files


def errors():
    result = []
    for path, text in generated().items():
        current = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
        if current != text:
            result.append(f"{os.path.relpath(path, ROOT)} is out of date (python tools/class_methods.py gen)")
    return result


def main():
    if sys.argv[1:] == ["gen"]:
        for path, text in generated().items():
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
        sources = registrations()
        print(", ".join(f"{c.name} {len(methods(c, sources)[0])}" for c in CLASSES))
        return 0
    if sys.argv[1:] == ["skipped"]:
        sources = registrations()
        for cls in CLASSES:
            print(cls.name + ":", " ".join(methods(cls, sources)[1]) or "-")
        return 0
    if sys.argv[1:] == ["check"]:
        problems = errors()
        print("\n".join(problems) or "class methods: up to date")
        return 1 if problems else 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
