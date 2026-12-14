#!/usr/bin/env python3
"""Declarations of our replacements by original address (standalone stage 3).

To name a replaced function through S3RE_CALL (src/s3re/game/call.h) a
file needs a declaration of our function with its exact C++ type (the
direct-call build links against it, so a wrong one fails to link). Code
that names many functions it doesn't otherwise know (the compiler stubs:
deleting destructors, thunks; later the vtables) gets them from a header
this tool writes.

For each address: the registration there (S3RE_HOOK*, S3RE_HOST_*; the
last identifier of its arguments is our function, as in call_lint.py),
the function's definition (its signature as written, and the namespaces
around it), and the types in the signature. A type is resolved where the
definition sees it: an alias (`using Self = X;`) becomes its target, a
qualified name (`ai::WrappedPos`) is looked up from the function's
namespace outwards. Pointer and reference parameters only need the type
declared, so the header forward-declares each struct in its namespace.

Not declarable (reported, exit code 1): no registration or definition,
a function or type in an anonymous namespace, an enum or a type used by
value (needs its definition: include its header by hand), overloaded
names.

Usage:
  python tools/declare_callees.py --out HEADER --title TEXT ADDRESS... | @FILE
      FILE holds addresses, one per line (# comments allowed)
  python tools/declare_callees.py --name ADDRESS   the qualified name only
"""

from __future__ import annotations

import argparse
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import call_lint  # noqa: E402

ROOT = call_lint.ROOT
SRC = os.path.join(ROOT, "src", "s3re")

BUILTIN = {"void", "char", "bool", "short", "int", "long", "float", "double", "unsigned", "signed",
           "const", "volatile", "struct", "class", "wchar_t", "__int64"}
STD_OK = re.compile(r"^std::(u?int(8|16|32|64)_t|uintptr_t|intptr_t|size_t|ptrdiff_t)$")
WIN_OK = {"HWND", "HANDLE", "HINSTANCE", "HRESULT", "DWORD", "WORD", "BYTE", "BOOL", "UINT", "LPARAM", "WPARAM",
          "LRESULT", "LONG", "ULONG", "HDC", "HFONT", "HBITMAP", "RECT", "POINT", "LPCSTR", "LPSTR", "GUID",
          "HMENU", "HKEY", "FILETIME", "SYSTEMTIME", "MSG", "va_list", "SOCKET", "LPVOID", "LPCVOID",
          "WNDCLASSA", "WNDCLASSEXA", "LPRECT", "HPALETTE", "HGDIOBJ", "HICON", "HCURSOR", "HBRUSH"}
CALLCONV = re.compile(r"\b__(fastcall|cdecl|stdcall|thiscall)\b")


class NotDeclarable(Exception):
    pass


def strip_code(text):
    """The text without comments, string and character literals (line count kept)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            i = n if j < 0 else j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append("\n" * text.count("\n", i, j))
            i = j
        elif c in "\"'" and not (c == "'" and i > 0 and (text[i - 1].isalnum())):  # 1'000 digit separators
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(c + c)
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def namespace_stacks(lines):
    """The namespace stack (parts; '<anon>' for an anonymous one) at the start of each line."""
    stacks, opened, depth = [], [], 0  # opened: (depth inside, names)
    for line in lines:
        stacks.append([name for _d, names in opened for name in names])
        m = re.match(r"^\s*namespace\s*([\w:]*)\s*\{", line)
        for k, ch in enumerate(line):
            if ch == "{":
                depth += 1
                if m and k == line.index("{"):
                    opened.append((depth, m.group(1).split("::") if m.group(1) else ["<anon>"]))
            elif ch == "}":
                while opened and opened[-1][0] == depth:
                    opened.pop()
                depth -= 1
    return stacks


_stripped = {}


def stripped_lines(path):
    if path not in _stripped:
        text = strip_code(text_of(path))
        lines = text.split("\n")
        _stripped[path] = (lines, namespace_stacks(lines))
    return _stripped[path]


def qualify(stack):
    return "::".join(part for part in stack if part != "<anon>")


THUNK_MACRO = re.compile(r"\bS3RE_THUNK_\w+\(\s*(\w+)\s*,")


_texts = {}


def text_of(path):
    if path not in _texts:
        with open(path, encoding="utf-8", errors="replace") as f:
            _texts[path] = f.read()
    return _texts[path]


def all_sources():
    for folder, _dirs, files in os.walk(SRC):
        for name in files:
            if name.endswith((".h", ".cpp")):
                yield os.path.join(folder, name)


def find_definition(name, path):
    """(signature text, namespace stack) of `name`'s definition in `path`."""
    lines, stacks = stripped_lines(path)
    found = []
    for i, line in enumerate(lines):
        m = THUNK_MACRO.search(line)
        if m and m.group(1) == name:  # a naked thunk made by a macro (msvc6/thunks.h)
            found.append((f"void __cdecl {name}()", stacks[i]))
            continue
        if not re.search(r"\b" + re.escape(name) + r"\(", line):
            continue
        if not CALLCONV.search(line.split(name + "(")[0]):
            if "__declspec(naked)" not in line:
                continue
            line = re.sub(r"\b" + re.escape(name) + r"\(", "__cdecl " + name + "(", line, count=1)  # MSVC's default
        head = line.split(name + "(")[0]
        if line.lstrip().startswith(("using", "return", "#")) or "=" in head or "(" in head.replace(
                "__declspec(naked)", ""):
            continue
        sig, j = line, i
        while not re.search(r"\)\s*(const\s*)?(\{|;)", sig) and j + 1 < len(lines):
            j += 1
            sig += " " + lines[j].strip()
        tail = sig.rstrip()
        if tail.endswith(";"):
            continue  # a declaration
        found.append((sig, stacks[i]))
    if not found:
        found = macro_definitions(name, path, lines, stacks)
    if not found:
        raise NotDeclarable(f"{name}: no definition in {os.path.relpath(path, ROOT)}")
    if len({re.sub(r"\s+", "", f[0].split("{")[0]) for f in found}) > 1:
        raise NotDeclarable(f"{name}: {len(found)} definitions (overloads?) in {os.path.relpath(path, ROOT)}")
    sig, stack = found[0]
    sig = sig.split("{")[0]
    sig = re.sub(r"__declspec\(naked\)\s*", "", sig)
    sig = re.sub(r"\s+", " ", sig).replace("( ", "(").replace(" )", ")").replace(" ,", ",").strip()
    return sig, stack


def macro_definitions(name, path, lines, stacks):
    """Definitions made by a function-like macro of the file: `M(name, ...)` where M's body defines
    `... __conv param(...) {` (e.g. net/lobby_message_handler.cpp's S3RE_LOBBY_UNHANDLED)."""
    raw = text_of(path).replace("\\\n", " ")
    macros = {m.group(1): (m.group(2).replace(" ", "").split(","), m.group(3))
              for m in re.finditer(r"^\s*#\s*define\s+(\w+)\(([^)]*)\)(.*)$", raw, re.M)}
    found = []
    for i, line in enumerate(lines):
        for m in re.finditer(r"\b(\w+)\(\s*" + re.escape(name) + r"\s*[,)]", line):
            if m.group(1) not in macros or line.lstrip().startswith("#"):
                continue
            params, body = macros[m.group(1)]
            args = line[m.end(1) + 1:].split(")")[0].split(",")
            for param, arg in zip(params, args):
                body = re.sub(r"\b" + re.escape(param) + r"\b", arg.strip(), body)
            body = strip_code(body)
            d = re.search(r"([^;{}]*\b" + re.escape(name) + r"\([^)]*\)\s*(const\s*)?)\{", body)
            if d and CALLCONV.search(d.group(1).split(name + "(")[0]):
                found.append((d.group(1).strip() + " {", stacks[i]))
    return found


_type_index = None
_using_namespaces = None


def using_namespaces(path):
    """[(namespace stack where it is, named namespace)] of the `using namespace X;` lines in `path`."""
    global _using_namespaces
    if _using_namespaces is None:
        _using_namespaces = {}
    if path not in _using_namespaces:
        lines, stacks = stripped_lines(path)
        _using_namespaces[path] = [(stack, m.group(1).split("::")) for line, stack in zip(lines, stacks)
                                   for m in [re.match(r"^\s*using\s+namespace\s+([\w:]+)\s*;", line)] if m]
    return _using_namespaces[path]


def type_index():
    """type name -> list of (kind, target or None, namespace stack, path)."""
    global _type_index
    if _type_index is None:
        _type_index = {}
        for path in all_sources():
            lines, stacks = stripped_lines(path)
            for line, stack in zip(lines, stacks):
                m = re.match(r"^\s*(?:struct|class|union)\s+(?:alignas\(\d+\)\s+)?(\w+)\s*(?:final\s*)?(?::[^{;]*)?\{",
                             line) or re.match(r"^\s*(?:struct|class|union)\s+(\w+)\s*$", line)
                if m:
                    _type_index.setdefault(m.group(1), []).append(("struct", None, stack, path))
                    continue
                m = re.match(r"^\s*enum\s+(?:class\s+)?(\w+)", line)
                if m:
                    _type_index.setdefault(m.group(1), []).append(("enum", None, stack, path))
                    continue
                m = re.match(r"^\s*using\s+(\w+)\s*=\s*([\w:]+)\s*;", line)
                if m:
                    _type_index.setdefault(m.group(1), []).append(("alias", m.group(2), stack, path))
                    continue
                m = re.match(r"^\s*using\s+([\w:]+::(\w+))\s*;", line)
                if m:
                    _type_index.setdefault(m.group(2), []).append(("alias", m.group(1), stack, path))
    return _type_index


def resolve_type(name, stack, path, depth=0):
    """Fully qualified struct name (without leading ::) for `name` as seen from `stack` in `path`."""
    if depth > 5:
        raise NotDeclarable(f"type {name}: alias loop")
    parts = name.split("::")
    base = parts[-1]
    prefix = parts[:-1]
    if STD_OK.match(name) or name in BUILTIN or name in WIN_OK:
        return name, None
    # The definition's own file first: its `using a::X;` hides an X of a header it may not include.
    candidates = sorted(type_index().get(base, []), key=lambda c: c[3] != path)
    scopes = [stack[:k] for k in range(len(stack), -1, -1)]
    for where_used, target in using_namespaces(path):
        if [p for p in where_used] == stack[:len(where_used)]:
            scopes += [where_used[:k] + target for k in range(len(where_used), -1, -1)]
    for scope in scopes:
        wanted = [p for p in scope if p != "<anon>"] + prefix
        for kind, target, where, wpath in candidates:
            if [p for p in where if p != "<anon>"] != wanted:
                continue
            if wpath != path and ("<anon>" in where or wpath.endswith(".cpp")):
                continue  # visible only in its own file
            if kind == "alias":
                return resolve_type(target, where, wpath, depth + 1)
            if "<anon>" in where:
                raise NotDeclarable(f"type {name} is in an anonymous namespace ({os.path.relpath(wpath, ROOT)})")
            if kind == "enum":
                raise NotDeclarable(f"type {name} is an enum ({os.path.relpath(wpath, ROOT)})")
            return "::".join(wanted + [base]), wpath
    raise NotDeclarable(f"type {name} not found from {qualify(stack)} ({os.path.relpath(path, ROOT)})")


TYPE_TOKEN = re.compile(r"(?<![\w:])((?:\w+::)*\w+)(?![\w:])")


def declaration(address, registrations):
    """(function namespace, declaration line, forward-declared types, qualified name, headers to include)."""
    if address not in registrations:
        raise NotDeclarable(f"0x{address:08x}: no registration")
    macro, idents, relpath = registrations[address][0]
    name = idents[-1]
    path = os.path.join(ROOT, relpath)
    sig, stack = find_definition(name, path)
    if "<anon>" in stack:
        raise NotDeclarable(f"{name} is in an anonymous namespace ({relpath})")
    ns = qualify(stack)
    types = set()
    includes = set()
    head, params = sig.split(name + "(", 1)
    params = params.rsplit(")", 1)[0]

    def fix(segment, is_param):
        out = []
        pos = 0
        for m in TYPE_TOKEN.finditer(segment):
            token = m.group(1)
            out.append(segment[pos:m.start()])
            pos = m.end()
            if token in WIN_OK:
                includes.add("<windows.h>")
                out.append(token)
                continue
            if token in BUILTIN or STD_OK.match(token) or CALLCONV.match(token) or \
                    token in ("__fastcall", "__cdecl", "__stdcall"):
                out.append(token)
                continue
            rest = segment[m.end():].lstrip()
            before = segment[:m.start()].rstrip()
            # a parameter name: the last identifier before , or end, after a type
            if is_param and (rest == "" or rest.startswith((",", "["))) and before and before[-1] in "*&" + \
                    "abcdefghijklmnopqrstuvwxyz0123456789_ABCDEFGHIJKLMNOPQRSTUVWXYZ":
                out.append(token)
                continue
            if token.startswith("std::"):
                raise NotDeclarable(f"{name}: std type {token} (include its header by hand)")
            full, where = resolve_type(token, stack, path)
            if where is None:  # an alias of a built-in, std or Windows type
                if full in WIN_OK:
                    includes.add("<windows.h>")
                out.append(full)
                continue
            if rest.startswith(("*", "&", "const*", "const *", "const&", "const &")):
                types.add(full)
            elif where.endswith(".h"):  # used by value: needs the definition
                includes.add(os.path.relpath(where, SRC).replace("\\", "/"))
            else:
                raise NotDeclarable(f"{name}: type {token} used by value is defined in "
                                    f"{os.path.relpath(where, ROOT)} (move it to a header)")
            out.append(full)
        out.append(segment[pos:])
        return "".join(out)

    params_q = ", ".join(fix(p.strip(), True) for p in params.split(",")) if params.strip() else ""
    head_q = fix(head.strip(), False)
    decl = f"{head_q} {name}({params_q});"
    decl = re.sub(r"\s+", " ", decl).replace("* ", "* ").strip()
    rel = os.path.relpath(path, SRC).replace("\\", "/")
    return ns, f"{decl}  // 0x{address:06x} {rel}", types, f"{ns}::{name}" if ns else name, includes


def parse_addresses(items):
    out = []
    for item in items:
        if item.startswith("@"):
            with open(item[1:], encoding="utf-8") as f:
                for line in f:
                    line = line.split("#")[0].strip()
                    if line:
                        out.append(int(line, 16))
        else:
            out.append(int(item, 16))
    return out


def scan_calls(paths, constants):
    """The addresses the S3RE_CALL sites of these files name, in order."""
    out = []
    for path in paths:
        text = call_lint.strip_comments(text_of(path))
        for m in call_lint.CALL_RE.finditer(text):
            address = m.group(1)
            if re.fullmatch(r"0x[0-9a-fA-F]+", address):
                out.append(int(address, 16))
            else:
                values = constants.get(address.split("::")[-1], set())
                if len(values) != 1:
                    raise SystemExit(f"{path}: S3RE_CALL address {address} is not a known constant")
                out.append(next(iter(values)))
    return out


def write_header(path, title, entries, types, command, includes=()):
    out = ["// Generated by tools/declare_callees.py: do not edit. Regenerate it with",
           f"//   python tools/declare_callees.py {command}", ""]
    for line in title:
        out.append(f"// {line}" if line else "//")
    out += ["", "#pragma once", ""] + [f'#include "{h}"' for h in sorted(includes) if not h.startswith("<")]
    out += [f"#include {h}" for h in sorted(includes) if h.startswith("<")]
    out += ([""] if includes else []) + ["#include <cstdint>", ""]
    by_ns = {}
    for full in sorted(types):
        ns, _, base = full.rpartition("::")
        by_ns.setdefault(ns, []).append(f"struct {base};")
    for ns in sorted(by_ns):
        out += [f"namespace {ns} {{"] + by_ns[ns] + [f"}}  // namespace {ns}", ""]
    funcs = {}
    for ns, decl in entries:
        funcs.setdefault(ns, []).append(decl)
    for ns in sorted(funcs):
        out += [f"namespace {ns} {{"] + funcs[ns] + [f"}}  // namespace {ns}", ""]
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(out))


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("addresses", nargs="*")
    parser.add_argument("--scan", action="append", default=[],
                        help="also every address the S3RE_CALL sites of this source file name")
    parser.add_argument("--out")
    parser.add_argument("--title", action="append", default=[])
    parser.add_argument("--name", action="store_true", help="print address -> qualified name only")
    args = parser.parse_args(argv)
    _texts_, _registered, constants, registrations = call_lint.scan()
    entries, types, failures, seen, includes = [], set(), [], set(), set()
    scanned = scan_calls([os.path.join(ROOT, p) for p in args.scan], constants)
    for address in parse_addresses(args.addresses) + scanned:
        if address in seen:
            continue
        seen.add(address)
        try:
            ns, decl, t, qualified, inc = declaration(address, registrations)
        except NotDeclarable as e:
            failures.append(str(e))
            continue
        if args.name:
            print(f"0x{address:08x} {qualified}")
        entries.append((ns, decl))
        types |= t
        includes |= inc
    if args.out:
        command = " ".join([f"--out {os.path.relpath(args.out, ROOT)}".replace("\\", "/")]
                           + [f"--scan {p}" for p in args.scan] + args.addresses
                           + [f'--title "{t}"' for t in args.title])
        write_header(args.out, args.title, entries, types, command, includes)
        print(f"{os.path.relpath(args.out, ROOT)}: {len(entries)} functions, {len(types)} types")
    for f in failures:
        print(f"not declarable: {f}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
