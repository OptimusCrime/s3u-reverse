"""Generates src/s3re/host/game_variables.cpp and game_imports.cpp (the
Windows functions, S3RE_IMPORT): the definitions of the
variables that game/globals.h declares with S3RE_GLOBAL
(direct build; game/global_access.h, standalone stage 3 step 8).

Usage:
  python tools/game_variables.py gen     write the file
  python tools/game_variables.py check   exit code 1 if it is out of date
"""

from __future__ import annotations

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, "src", "s3re", "game")
OUT = os.path.join(ROOT, "src", "s3re", "host", "game_variables.cpp")
DECLARATION = re.compile(r"^S3RE_GLOBAL\((\w+),\s*(0x[0-9a-fA-F]+),\s*([^;]+)\);", re.M)
OPEN_NAMESPACE = re.compile(r"^namespace ([\w:]+) \{", re.M)
PART = re.compile(r"^S3RE_GLOBAL_PART\((\w+),\s*(0x[0-9a-fA-F]+),\s*(\w+),\s*([^;]+)\);", re.M)
IMPORT = re.compile(r"^S3RE_IMPORT\(g_import(\w+),\s*(0x[0-9a-fA-F]+),\s*([^;]+)\);", re.M)
CONSTANT = re.compile(r"^S3RE_CONSTANT\((\w+),\s*(0x[0-9a-fA-F]+),\s*([^;]+)\);", re.M)
# Any other declaration with an address: where the object before it ends.
OTHER = re.compile(r"^S3RE_(?:\w*TEXT\w*|VTABLE|DATA_CONSTANT)\((?:std::\w+, )?(\w+),\s*(0x[0-9a-fA-F]+)", re.M)
CLOSE_NAMESPACE = re.compile(r"^\}  // namespace ([\w:]+)", re.M)

# The headers with the types globals.h only declares.
INCLUDES = [
    "game/ai/ai_layout.h",
    "game/framework/direct_input.h",
    "game/framework/structured_exception.h", "game/framework/win32_cdaudio_layout.h",
    "game/globals.h",
    "game/graphics/gfx_layout.h",
    "game/layout.h",
    "game/settlers/settler_groups.h",
    "game/ui/game_settings_layout.h",
    "watcom/value_vectors.h",
]


def variables(declaration=DECLARATION, headers=("globals.h",)):
    """[(address, name, type, namespace)] by address."""
    rows = []
    for header in headers:
        with open(os.path.join(GAME, header), encoding="utf-8") as f:
            text = f.read()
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


def layout_checks(rows):
    """static_asserts: no variable overlaps the next declared object, and
    every part lies inside its whole."""
    places = [(address, name, f"decltype({qualify(name, namespace)}.get())") for address, name, _, namespace in rows]
    variables_only = {name for _, name, _ in places}
    parts = []
    for header in ("globals.h", "tables.h"):
        with open(os.path.join(GAME, header), encoding="utf-8") as f:
            text = f.read()
        for name, address, kind in CONSTANT.findall(text):
            places.append((int(address, 16), name, None if "[]" in kind else f"decltype({name}.get())"))
        parts += PART.findall(text)
    places.sort(key=lambda place: place[0])
    out = []
    for (address, name, kind), (following, next_name, _) in zip(places, places[1:]):
        if name in variables_only:
            out.append(f"static_assert(0x{address:x} + sizeof({kind}) <= 0x{following:x},"
                       f' "{name} overlaps {next_name}");  // raw-ok')
    wholes = {name: (address, kind) for address, name, kind in places}
    for name, address, whole, kind in parts:
        start, whole_kind = wholes[whole]
        if whole_kind is None or "[]" in kind:
            continue  # a table of unknown length
        out.append(f"static_assert({address} >= 0x{start:x} && {address} + sizeof({kind}) <= "
                   f'0x{start:x} + sizeof({whole_kind}), "{name} is not inside {whole}");  // raw-ok')
    return out


CONSTANTS_OUT = os.path.join(ROOT, "src", "s3re", "host", "game_constants.cpp")
# Stored after each table: what follows it up to the next object we know, at
# least and at most (an index past the end reads what the original reads).
TAIL_LEAST = 256
TAIL_MOST = 8192
# Tables whose last entries are the next table's first ones, as the original
# reads them (constants: our two storages hold the same bytes).
SHARES_WITH_NEXT = {"g_growingTreeAnimations", "g_buildingWorkerSprites"}


def generate_constants():
    rows = variables(CONSTANT, ("globals.h", "tables.h"))
    starts = {row[0] for row in rows} | {row[0] for row in variables()}
    for header in ("texts.h", "vtables.h"):
        with open(os.path.join(GAME, header), encoding="utf-8") as f:
            starts |= {int(address, 16) for _, address in OTHER.findall(f.read())}
    starts = sorted(starts)
    out = ["// Generated by tools/game_variables.py gen from game/globals.h and",
           "// game/tables.h: do not edit.",
           "// The direct build's constant tables (S3RE_CONSTANT, game/global_access.h).", ""]
    out += [f'#include "{name}"' for name in INCLUDES]
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', "",
            "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", ""]
    sizes = {}
    by_namespace = {}
    for address, name, kind, namespace in rows:
        after = [start for start in starts if start > address]
        room = after[0] - address
        open_ended = "[]" in kind
        size = str(room) if open_ended else f"sizeof(decltype({name}.get()))"
        tail = min(max(TAIL_LEAST, 0 if open_ended else room), TAIL_MOST)
        sizes[name] = size if open_ended else f"sizeof(decltype({qualify(name, namespace)}.get()))"
        lines = [f"std::uint8_t {name}_storage[kConstantMargin + {size} + {tail}];"]
        if name in SHARES_WITH_NEXT:
            sizes[name] = str(room)
        elif not open_ended:
            lines.append(f'static_assert({size} <= {room}, "{name} overlaps what follows it");')
        by_namespace.setdefault(namespace, []).extend(lines)
        sizes[name] = (sizes[name], tail)
    for namespace, lines in sorted(by_namespace.items()):
        out += [f"namespace {namespace} {{", ""] + lines + ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::game {", "",
            "const GameConstantRow* GameConstants(std::size_t* count) {",
            "    static const GameConstantRow rows[] = {"]
    for address, name, _, namespace in rows:
        size, _ = sizes[name]
        out.append(f"        {{{qualify(name, namespace)}.original(), {qualify(name + '_storage', namespace)}, {size}, "
                   f"sizeof({qualify(name + '_storage', namespace)})}},")
    out += ["    };", "    *count = sizeof(rows) / sizeof(rows[0]);", "    return rows;", "}", "",
            "}  // namespace s3re::game", "", "#endif", ""]
    return "\n".join(out)


def qualify(name, namespace):
    return name if namespace == "s3re::game" else f"::{namespace}::{name}"


def generate():
    rows = variables()
    out = ["// Generated by tools/game_variables.py gen from game/globals.h: do not edit.",
           "// The direct build's variables (S3RE_GLOBAL, game/global_access.h).",
           ""]
    out += [f'#include "{name}"' for name in INCLUDES]
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', "",
            "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", ""]
    by_namespace = {}
    for address, name, kind, namespace in rows:
        by_namespace.setdefault(namespace, []).append((address, name, kind))
    for namespace, entries in sorted(by_namespace.items()):
        out += [f"namespace {namespace} {{", ""]
        out += [f"constinit const GameVariable<{kind}> {name}{{0x{address:x}}};  // raw-ok"
                for address, name, kind in entries]
        out += ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::game {", ""]
    out += layout_checks(rows)
    out += ["",
            "const GameVariableRow* GameVariables(std::size_t* count) {",
            "    static const GameVariableRow rows[] = {"]
    for _, name, _, namespace in rows:
        qualified = qualify(name, namespace)
        out.append(f'        RowOf("{name}", {qualified}),')
    out += ["    };",
            "    *count = sizeof(rows) / sizeof(rows[0]);",
            "    return rows;",
            "}", "", "}  // namespace s3re::game", "", "#endif", ""]
    return "\n".join(out)


IMPORTS_OUT = os.path.join(ROOT, "src", "s3re", "host", "game_imports.cpp")
# Functions of ours instead of the one of that name in Windows.
OUR_IMPORTS = {
    "MciSendCommandA": "s3re::host_exe::CdAudioLoggedSendCommand",  # host/cd_audio.cpp
    "InterlockedExchange": "s3re::host::ExchangeLong",  # a compiler intrinsic: no address
}
# The names Windows writes with a small first letter.
SMALL_INITIAL = ("Lstr", "Mci", "Time", "Wsprintf", "Wvsprintf")


def windows_name(name):
    return name[0].lower() + name[1:] if name.startswith(SMALL_INITIAL) else name


def generate_imports():
    rows = []
    for header in ("globals.h", "tables.h"):
        with open(os.path.join(GAME, header), encoding="utf-8") as f:
            text = f.read()
        for match in IMPORT.finditer(text):
            events = [(m.start(), m.group(1)) for m in OPEN_NAMESPACE.finditer(text, 0, match.start())]
            events += [(m.start(), None) for m in CLOSE_NAMESPACE.finditer(text, 0, match.start())]
            stack = []
            for _, name in sorted(events, key=lambda e: e[0]):
                stack.append(name) if name else stack.pop()
            rows.append((match.group(1), match.group(2), " ".join(match.group(3).split()), "::".join(stack)))
    rows.sort()
    out = ["// Generated by tools/game_variables.py gen from game/globals.h and",
           "// game/tables.h: do not edit.",
           "// The Windows functions the game calls (S3RE_IMPORT, game/global_access.h),",
           "// as imports of our own program (the direct build).", "",
           '#include "game/globals.h"', '#include "game/tables.h"', '#include "host/our_data.h"', "",
           "#if defined(S3RE_DIRECT_CALLS) && S3RE_DIRECT_CALLS", "",
           '#include "host/cd_audio.h"', "",
           "#include <windows.h>", "",
           "#include <mmsystem.h>", "#include <objbase.h>", "#include <rpc.h>", "#include <shellapi.h>", ""]
    for namespace in sorted({row[3] for row in rows}):
        out += [f"namespace {namespace} {{", ""]
        out += [f"constinit const GameVariable<{kind}> g_import{name}{{{address}}};  // raw-ok"
                for name, address, kind, where in rows if where == namespace]
        out += ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::host {", "",
            "namespace {",
            "",
            "LONG __stdcall ExchangeLong(volatile LONG* target, LONG value) {",
            "    return InterlockedExchange(target, value);",
            "}",
            "",
            "}  // namespace",
            "",
            "// Purpose: Puts the Windows functions into the variables the game calls them by.",
            "void FillGameImports() {"]
    for name, _, kind, namespace in rows:
        function = OUR_IMPORTS.get(name, windows_name(name))
        out.append(f"    {namespace}::g_import{name} = reinterpret_cast<{qualified_type(kind, namespace)}>(&::{function});")
    out += ["}", "", "}  // namespace s3re::host", "", "#endif", ""]
    return "\n".join(out)


def qualified_type(kind, namespace):
    """The type as seen from outside: decltype would need the variable."""
    return kind if kind.startswith(("void*", "std::")) else f"{namespace}::{kind}"


def up_to_date():
    if not os.path.exists(CONSTANTS_OUT):
        return False
    with open(CONSTANTS_OUT, encoding="utf-8") as f:
        if f.read() != generate_constants():
            return False
    if not os.path.exists(IMPORTS_OUT):
        return False
    with open(IMPORTS_OUT, encoding="utf-8") as f:
        if f.read() != generate_imports():
            return False
    if not os.path.exists(OUT):
        return False
    with open(OUT, encoding="utf-8") as f:
        return f.read() == generate()


def main():
    action = sys.argv[1] if len(sys.argv) > 1 else ""
    if action == "gen":
        text = generate()
        with open(OUT, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
        with open(CONSTANTS_OUT, "w", encoding="utf-8", newline="\n") as f:
            f.write(generate_constants())
        with open(IMPORTS_OUT, "w", encoding="utf-8", newline="\n") as f:
            f.write(generate_imports())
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
