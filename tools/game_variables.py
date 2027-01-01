"""Generates src/s3re/host/game_variables.cpp: the definitions of the
variables that game/globals.h declares with S3RE_GLOBAL
(direct build; game/global_access.h, standalone stage 3 step 8).

Usage:
  python tools/game_variables.py gen     write the file
  python tools/game_variables.py check   exit code 1 if it is out of date
"""

from __future__ import annotations
import generated_file  # noqa: E402

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "src", "s3re", "game")
OUT = os.path.join(ROOT, "src", "s3re", "host", "game_variables.cpp")
DECLARATION = re.compile(r"^S3RE_GLOBAL\(\s*(\w+),\s*(0x[0-9a-fA-F]+),\s*([^;]+)\);", re.M)
OPEN_NAMESPACE = re.compile(r"^namespace ([\w:]+) \{", re.M)
PART = re.compile(r"^S3RE_GLOBAL_PART\(\s*(\w+),\s*(0x[0-9a-fA-F]+),\s*(\w+),\s*([^;]+)\);", re.M)
CONSTANT = re.compile(r"^S3RE_CONSTANT\(\s*(\w+),\s*(0x[0-9a-fA-F]+),\s*([^;]+)\);", re.M)
# The texts' declarations: where the object before one ends.
OTHER = re.compile(r"^S3RE_\w*TEXT\w*\((\w+),\s*(0x[0-9a-fA-F]+)", re.M)
CLOSE_NAMESPACE = re.compile(r"^\}  // namespace ([\w:]+)", re.M)

# The headers with the types globals.h only declares.
INCLUDES = [
    "game/ai/ai_layout.h",
    "game/framework/direct_input.h",
    "game/framework/win32_cdaudio_layout.h",
    "game/globals.h",
    "game/graphics/gfx_layout.h",
    "game/layout.h",
    "game/settlers/settler_groups.h",
    "game/ui/game_settings_layout.h",
    "containers/vector.h",
]


# The bytes in S3.EXE of types, where a pointer has 4. A struct is only here if it holds pointers: any other has the
# same size in our program, and the compiler is asked for it.
SCALARS = {"bool": 1, "char": 1, "std::int8_t": 1, "std::uint8_t": 1, "char16_t": 2, "std::int16_t": 2,
           "std::uint16_t": 2, "std::int32_t": 4, "std::uint32_t": 4, "float": 4, "double": 8}
STRUCTS_WITH_POINTERS = {"DSErrorName": 8, "KnownMapEntry": 12, "framework::DirectInputDataFormat": 24}
TYPE = re.compile(r"^(?:const |volatile )*([\w:]+?)((?: ?\*(?: ?const)?)*) ?((?:\[\w*\])*)$")
COUNT = re.compile(r"^(?:inline )?constexpr std::size_t (k\w+) = ([0-9a-fA-Fx ()/+*-]+);", re.M)


def read_header(name):
    with open(os.path.join(GAME, name), encoding="utf-8") as f:
        return f.read()


COUNTS = {name: eval(value.replace("/", "//"))  # (digits and signs only)
          for header in ("globals.h", "tables.h") for name, value in COUNT.findall(read_header(header))}


def original_bytes(kind):
    """(the bytes of a type in S3.EXE, whether it holds pointers); None for the bytes of a struct without pointers and
    of an array of unknown length."""
    match = TYPE.match(kind)
    if not match:
        sys.exit(f"{kind}: a type this script doesn't understand")
    name, pointer, extents = match.groups()
    pointers = bool(pointer) or name in STRUCTS_WITH_POINTERS
    size = 4 if pointer else STRUCTS_WITH_POINTERS.get(name, SCALARS.get(name))
    for extent in re.findall(r"\[(\w*)\]", extents):
        if size is None or not extent:
            return None, pointers
        size *= COUNTS[extent] if extent in COUNTS else int(extent, 0)
    return size, pointers


def size_columns(expression, kind):
    """Of a row: the bytes in S3.EXE, and what fills an object with pointers (host/widen.h)."""
    size, pointers = original_bytes(kind)
    return (str(size), f"WidenOf<{expression}>()") if pointers else (None, "nullptr")


def variables(declaration=DECLARATION, headers=("globals.h",)):
    """[(address, name, type, namespace)] by address."""
    rows = []
    for header in headers:
        text = read_header(header)
        events = [(m.start(), "open", m.group(1)) for m in OPEN_NAMESPACE.finditer(text)]
        events += [(m.start(), "close", m.group(1)) for m in CLOSE_NAMESPACE.finditer(text)]
        events += [(m.start(), "variable", m) for m in declaration.finditer(text)]
        stack = []
        for _, kind, value in sorted(events, key=lambda e: e[0]):
            if kind == "open":
                stack.append(value)
            elif kind == "close":
                stack.pop()
            else:
                rows.append((int(value.group(2), 16), value.group(1), " ".join(value.group(3).split()),
                             "::".join(stack)))
    return sorted(rows)


def starts():
    """The addresses of all objects we know in S3.EXE's data, sorted."""
    known = {row[0] for row in variables()} | {row[0] for row in variables(CONSTANT, ("globals.h", "tables.h"))}
    return sorted(known | {int(address, 16) for _, address in OTHER.findall(read_header("texts.h"))})


def room_checks(rows, known):
    """Stops if an object of `rows` reaches into the next one of S3.EXE. Returns the static_asserts for those whose size
    only the compiler knows."""
    out = []
    for address, name, kind, namespace in rows:
        following = [start for start in known if start > address]
        if "[]" in kind or name in SHARES_WITH_NEXT or not following:
            continue
        size, _ = original_bytes(kind)
        room = following[0] - address
        if size is None:
            out.append(f"static_assert(sizeof(decltype({qualify(name, namespace)}.get())) <= {room}, "
                       f'"{name} overlaps what follows it");')
        elif size > room:
            sys.exit(f"{name} overlaps what follows it: {size} bytes, room for {room}")
    return out


def part_checks():
    """The same for the parts (S3RE_GLOBAL_PART), which have to lie inside their wholes."""
    wholes = {row[1]: row for row in variables() + variables(CONSTANT, ("globals.h", "tables.h"))}
    out = []
    for name, address, whole, kind in PART.findall(read_header("globals.h") + read_header("tables.h")):
        start, _, whole_kind, namespace = wholes[whole]
        if "[]" in kind or "[]" in whole_kind:
            continue  # a table of unknown length
        offset = int(address, 16) - start
        size, whole_size = original_bytes(kind)[0], original_bytes(whole_kind)[0]
        if offset < 0 or size is None or (whole_size is not None and offset + size > whole_size):
            sys.exit(f"{name} is not inside {whole}")
        if whole_size is None:
            out.append(f"static_assert({offset + size} <= sizeof(decltype({qualify(whole, namespace)}.get())), "
                       f'"{name} is not inside {whole}");')
    return out


CONSTANTS_OUT = os.path.join(ROOT, "src", "s3re", "host", "game_constants.cpp")
# Stored after each table: what follows it up to the next object we know, at
# least and at most (an index past the end reads what the original reads).
TAIL_LEAST = 256
TAIL_MOST = 8192
# Tables whose last entries are the next table's first ones, as the original
# reads them (constants: our two storages hold the same bytes).
SHARES_WITH_NEXT = {"g_growingTreeAnimations", "g_buildingWorkerSprites"}
# Names of their own for a part of a table without a length: the table goes on after them. (g_raceRankAnimations is
# slot 401 of g_raceAnimations, which has 446: cut there, the slots from 418 on (Amazon temples, beekeeper, mead
# maker, alchemist, the small temples' cup) were other tables' bytes, and drawing a small temple crashed.)
PARTS_OF_TABLES = {"g_raceAnimations": {"g_raceRankAnimations"}}


def generate_constants():
    rows = variables(CONSTANT, ("globals.h", "tables.h"))
    known = starts()
    out = ["// Generated by tools/game_variables.py gen from game/globals.h and",
           "// game/tables.h: do not edit.",
           "// The program's constant tables (S3RE_CONSTANT, game/global_access.h).", ""]
    out += [f'#include "{name}"' for name in INCLUDES]
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', '#include "host/widen.h"', ""]
    sizes = {}
    by_namespace = {}
    addresses = {row[1]: row[0] for row in rows}
    for address, name, kind, namespace in rows:
        parts = {addresses[part] for part in PARTS_OF_TABLES.get(name, ())}
        after = [start for start in known if start > address and start not in parts]
        room = after[0] - address
        open_ended = "[]" in kind
        size = str(room) if open_ended else f"sizeof(decltype({name}.get()))"
        tail = min(max(TAIL_LEAST, 0 if open_ended else room), TAIL_MOST)
        sizes[name] = size if open_ended else f"sizeof(decltype({qualify(name, namespace)}.get()))"
        lines = [f"S3RE_TABLE_ALIGNMENT std::uint8_t {name}_storage[kConstantMargin + {size} + {tail}];"]
        if name in SHARES_WITH_NEXT:
            sizes[name] = str(room)
        by_namespace.setdefault(namespace, []).extend(lines)
        sizes[name] = (sizes[name], tail)
    for namespace, lines in sorted(by_namespace.items()):
        out += [f"namespace {namespace} {{", ""] + lines + ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::game {", ""] + room_checks(rows, known) + ["",
            "const GameConstantRow* GameConstants(std::size_t* count) {",
            "    static const GameConstantRow rows[] = {"]
    for _, name, kind, namespace in rows:
        size, _ = sizes[name]
        original, widen = size_columns(f"decltype({qualify(name, namespace)}.get())", kind)
        out.append(f"        {{{qualify(name, namespace)}.original(), {qualify(name + '_storage', namespace)}, {size}, "
                   f"sizeof({qualify(name + '_storage', namespace)}), {original or size}, {widen}}},")
    out += ["    };", "    *count = sizeof(rows) / sizeof(rows[0]);", "    return rows;", "}", "",
            "}  // namespace s3re::game", ""]
    return "\n".join(out)


def qualify(name, namespace):
    return name if namespace == "s3re::game" else f"::{namespace}::{name}"


def generate():
    rows = variables()
    out = ["// Generated by tools/game_variables.py gen from game/globals.h: do not edit.",
           "// The program's variables (S3RE_GLOBAL, game/global_access.h).",
           ""]
    out += [f'#include "{name}"' for name in INCLUDES]
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', '#include "host/widen.h"', ""]
    by_namespace = {}
    for address, name, kind, namespace in rows:
        by_namespace.setdefault(namespace, []).append((address, name, kind))
    for namespace, entries in sorted(by_namespace.items()):
        out += [f"namespace {namespace} {{", ""]
        out += [f"constinit const GameVariable<{kind}> {name}{{0x{address:x}}};  // raw-ok"
                for address, name, kind in entries]
        out += ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::game {", ""]
    out += room_checks(rows, starts())
    out += part_checks()
    out += ["",
            "const GameVariableRow* GameVariables(std::size_t* count) {",
            "    static const GameVariableRow rows[] = {"]
    for _, name, kind, namespace in rows:
        qualified = qualify(name, namespace)
        size = f"sizeof(decltype({qualified}.get()))"
        original, widen = size_columns(f"decltype({qualified}.get())", kind)
        out.append(f'        {{"{name}", {qualified}.original(), {qualified}.storage(), {size}, {original or size}, '
                   f"{widen}}},")
    out += ["    };",
            "    *count = sizeof(rows) / sizeof(rows[0]);",
            "    return rows;",
            "}", "", "}  // namespace s3re::game", ""]
    return "\n".join(out)


def up_to_date():
    if not os.path.exists(CONSTANTS_OUT):
        return False
    with open(CONSTANTS_OUT, encoding="utf-8") as f:
        if f.read() != generate_constants():
            return False
    if not os.path.exists(OUT):
        return False
    with open(OUT, encoding="utf-8") as f:
        return f.read() == generate()


def main():
    action = sys.argv[1] if len(sys.argv) > 1 else ""
    if action == "gen":
        text = generate()
        generated_file.write(OUT, text)
        generated_file.write(CONSTANTS_OUT, generate_constants())
        print(f"{len(variables())} variables")
        return 0
    if action == "check":
        ok = up_to_date()
        print("game_variables.cpp is " + ("up to date" if ok else "out of date: python tools/game_variables.py gen"))
        return 0 if ok else 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
