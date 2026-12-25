"""Generates src/s3re/host/game_variables.cpp and game_imports.cpp (the
Windows functions, S3RE_IMPORT): the definitions of the
variables that game/globals.h declares with S3RE_GLOBAL
(direct build; game/global_access.h, standalone stage 3 step 8).

Usage:
  python tools/game_variables.py gen     write the file
  python tools/game_variables.py check   exit code 1 if it is out of date
"""

from __future__ import annotations
import generated_file  # noqa: E402

import json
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
OTHER = re.compile(r"^S3RE_(?:\w*TEXT\w*|VTABLE|DATA_CONSTANT|CLASS_RECORD)\((?:[\w:]+, )?(\w+),\s*(0x[0-9a-fA-F]+)", re.M)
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


# The bytes in S3.EXE of the variables and tables that hold pointers, which are
# bigger in a 64-bit build. The 32-bit build checks each against its type; the
# 64-bit one stops at start if another table with pointers is missing here.
with open(os.path.join(ROOT, "tools", "original_sizes.json"), encoding="utf-8") as sizes_file:
    ORIGINAL_SIZES = json.load(sizes_file)


def size_checks(rows):
    """static_asserts (32-bit): ORIGINAL_SIZES agrees with the types."""
    return [f"static_assert(sizeof(void*) != 4 || sizeof(decltype({qualify(name, namespace)}.get())) == "
            f"{ORIGINAL_SIZES[name]});" for _, name, _, namespace in rows if name in ORIGINAL_SIZES]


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
            out.append(f"static_assert(sizeof(void*) != 4 || 0x{address:x} + sizeof({kind}) <= 0x{following:x},"
                       f' "{name} overlaps {next_name}");  // raw-ok')
    wholes = {name: (address, kind) for address, name, kind in places}
    for name, address, whole, kind in parts:
        start, whole_kind = wholes[whole]
        if whole_kind is None or "[]" in kind:
            continue  # a table of unknown length
        out.append(f"static_assert(sizeof(void*) != 4 || ({address} >= 0x{start:x} && {address} + sizeof({kind}) <= "
                   f'0x{start:x} + sizeof({whole_kind})), "{name} is not inside {whole}");  // raw-ok')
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
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', '#include "host/widen.h"', "",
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
        lines = [f"S3RE_TABLE_ALIGNMENT std::uint8_t {name}_storage[kConstantMargin + {size} + {tail}];"]
        if name in SHARES_WITH_NEXT:
            sizes[name] = str(room)
        elif not open_ended:
            lines.append(f'static_assert(sizeof(void*) != 4 || {size} <= {room}, "{name} overlaps what follows it");')
        by_namespace.setdefault(namespace, []).extend(lines)
        sizes[name] = (sizes[name], tail)
    for namespace, lines in sorted(by_namespace.items()):
        out += [f"namespace {namespace} {{", ""] + lines + ["", f"}}  // namespace {namespace}", ""]
    out += ["namespace s3re::game {", ""] + size_checks(rows) + ["",
            "const GameConstantRow* GameConstants(std::size_t* count) {",
            "    static const GameConstantRow rows[] = {"]
    for address, name, _, namespace in rows:
        size, _ = sizes[name]
        out.append(f"        {{{qualify(name, namespace)}.original(), {qualify(name + '_storage', namespace)}, {size}, "
                   f"sizeof({qualify(name + '_storage', namespace)}), {ORIGINAL_SIZES.get(name, size)}, "
                   + (f"WidenOf<decltype({qualify(name, namespace)}.get())>()" if name in ORIGINAL_SIZES else "nullptr")
                   + "},")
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
    out += ['#include "game/tables.h"', '#include "host/our_data.h"', '#include "host/widen.h"', "",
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
    out += size_checks(rows)
    out += ["",
            "const GameVariableRow* GameVariables(std::size_t* count) {",
            "    static const GameVariableRow rows[] = {"]
    for _, name, _, namespace in rows:
        qualified = qualify(name, namespace)
        size = f"sizeof(decltype({qualified}.get()))"
        out.append(f'        {{"{name}", {qualified}.original(), reinterpret_cast<std::uint8_t*>({qualified}.address()), '
                   f"{size}, {ORIGINAL_SIZES.get(name, size)}, "
                   + (f"WidenOf<decltype({qualified}.get())>()" if name in ORIGINAL_SIZES else "nullptr") + "},")
    out += ["    };",
            "    *count = sizeof(rows) / sizeof(rows[0]);",
            "    return rows;",
            "}", "", "}  // namespace s3re::game", "", "#endif", ""]
    return "\n".join(out)


IMPORTS_OUT = os.path.join(ROOT, "src", "s3re", "host", "game_imports.cpp")
# Functions of ours instead of the one of that name in Windows.
OUR_IMPORTS = {
    # (the same functions in 32-bit; these take a pointer in 64-bit)
    "GetWindowLongA": "GetWindowLongPtrA",
    "SetWindowLongA": "SetWindowLongPtrA",
    "MciSendCommandA": "s3re::host_exe::CdAudioLoggedSendCommand",  # host/cd_audio.cpp
    "InterlockedExchange": "s3re::host::ExchangeLong",  # a compiler intrinsic: no address
}
# The names Windows writes with a small first letter.
SMALL_INITIAL = ("Lstr", "Mci", "Time", "Wsprintf", "Wvsprintf")


def windows_name(name):
    return name[0].lower() + name[1:] if name.startswith(SMALL_INITIAL) else name


# What the portable program answers itself (src/portable/system), not through the import table.
ANSWERED_THERE = re.compile(
    r"^(Reg(?!isterClass)\w+"
    # threads, clock, files, memory, program, text_format (CoCreateInstance: until host/components.h)
    r"|\w*(Event|EventA|Mutex\w*|Semaphore\w*|CriticalSection|Handle)|(?!Post)\w*Thread\w*|WaitFor\w+|Sleep|GetCurrentProcess"
    r"|Time\w+|FileTime\w+|GetSystemTime\w*|GetTickCount|QueryPerformance\w+"
    r"|\w*File(A|NameA|Size|Time|Pointer|MappingA|AttributesA)?|MapViewOfFile|FindClose|\w*DirectoryA|GetDriveTypeA|GetTempPathA"
    r"|Virtual\w+|HeapAlloc|GetSystemInfo|GlobalMemoryStatus"
    r"|[GS]etLastError|SetErrorMode|FormatMessageA|LocalFree|OutputDebugStringA|RaiseException|GetVersionExA|GetUserNameA"
    r"|\w*Library(A)?|GetProcAddress|GetModule\w+|ShellExecuteExA|Co(CreateGuid|Initialize|Uninitialize)|Rpc\w+|Uuid\w+"
    r"|Lstr\w+|Wsprintf\w|Wvsprintf\w)$")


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
           '#include "host/import_check.h"', "", "#include <windows.h>", "",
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
        line = f"    {namespace}::g_import{name} = ImportAs<{qualified_type(kind, namespace)}>(&::{function});"
        out += ["#ifndef S3RE_PORTABLE", line, "#endif"] if ANSWERED_THERE.match(name) else [line]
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
        generated_file.write(OUT, text)
        generated_file.write(CONSTANTS_OUT, generate_constants())
        generated_file.write(IMPORTS_OUT, generate_imports())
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
