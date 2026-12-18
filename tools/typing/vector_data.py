#!/usr/bin/env python3
"""Rewrites the uses of a Watcom vector's element block after
`watcom::PtrVector::data` became a `void*` (it was a 32-bit number).

Works from a build's error list: only expressions on (or next to) a line
the compiler rejected are touched, so other structs' `data` fields are left
alone. What it rewrites (E is the vector expression, `v.data`/`v->data`):

  reinterpret_cast<T*>(static_cast<std::uintptr_t>(E))   -> static_cast<T*>(E)
  reinterpret_cast<void*>(static_cast<std::uintptr_t>(E)) -> E
  reinterpret_cast<T*>([static_cast<std::uintptr_t>(]E + n[)]) -> reinterpret_cast<T*>(v.Bytes() + n)
  E = reinterpret_cast<std::uintptr_t>(p) / Word(p) / Address(p) ... -> E = p
  E = test::scene::SceneAt(k)                            -> E = test::scene::ScenePtr(k)
  Words(E) -> v.Words();  Ptr(E), Pointer(E), AsPointer<void>(E) -> E
  AsPointer<T>(E), As<T>(E)                              -> static_cast<T*>(E)

With --escape (a second pass, after building again), what is left and
still uses the block as a number gets the conversion written out, so that
it compiles as before and `tools/idiomatic.py` counts it as a cast to be
typed later:

  an integer use of E (arithmetic, a number parameter or variable)
                                                         -> reinterpret_cast<std::uintptr_t>(E)
  E = <number>;                                          -> E = reinterpret_cast<void*>(<number>);

Lines the compiler rejected for other reasons (follow-up errors) are
left alone; the rest is for hand editing.

Usage: python tools/typing/vector_data.py ERRORS [--write]
  ERRORS: the compiler's error lines (`file(line,col): error ...`), paths
  relative to src/ as MSVC prints them (s3re\\game\\...).
"""

from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
ERROR = re.compile(r"(?:.*[\\/])?(s3re[\\/][^(]*)\((\d+),\d+\): (?:fatal )?error")
# A vector expression whose element block is read: ends in .data / ->data.
VEC = r"[\w\[\]().&*>:-]*?\w(?:\.|->)data"
VEC_RE = re.compile(r"^\s*(\(?\s*[\w\[\]().&*>:-]*?\w\s*\)?)(\.|->)data\s*$")
TO_NUMBER = r"(?:reinterpret_cast<std::uint(?:ptr|32)_t>|static_cast<std::uint32_t>|static_cast<std::uintptr_t>|Word|Address)"


def balanced(text: str, start: int, open_: str, close: str) -> int:
    """Index just past the bracket matching the one at start."""
    depth = 0
    for i in range(start, len(text)):
        c = text[i]
        if c == open_:
            depth += 1
        elif c == close:
            depth -= 1
            if depth == 0:
                return i + 1
    return -1


def strip_to_number(expr: str) -> str:
    """static_cast<std::uintptr_t>(x) / Word(x) ... around the whole of expr -> x."""
    expr = expr.strip()
    while True:
        m = re.match(TO_NUMBER + r"\s*\(", expr)
        if not m:
            return expr
        end = balanced(expr, m.end() - 1, "(", ")")
        if end != len(expr):
            return expr
        expr = expr[m.end():end - 1].strip()


def vector_of(expr: str):
    """(vector, arrow) if expr is exactly `vector.data` / `vector->data`."""
    m = VEC_RE.match(expr)
    return (m[1].strip(), m[2]) if m else None


def bytes_of(vector: str, arrow: str) -> str:
    return f"{vector}{arrow}Bytes()"


def split_plus(expr: str):
    """(left, rest) at the first top-level '+', or None."""
    depth = 0
    for i, c in enumerate(expr):
        if c == ">" and expr[i - 1:i] == "-":
            continue
        if c in "([<":
            depth += 1
        elif c in ")]>":
            depth -= 1
        elif c == "+" and depth == 0 and expr[i + 1:i + 2] != "+" and expr[i - 1:i] != "+":
            return expr[:i].strip(), expr[i + 1:].strip()
    return None


def rewrite_casts(text: str, lines_wanted: set) -> tuple[str, int]:
    out, pos, edits = [], 0, 0
    for m in re.finditer(r"\breinterpret_cast\s*<", text):
        if m.start() < pos:
            continue
        line = text.count("\n", 0, m.start()) + 1
        targ_end = balanced(text, m.end() - 1, "<", ">")
        if targ_end < 0 or text[targ_end:targ_end + 1] != "(":
            continue
        arg_end = balanced(text, targ_end, "(", ")")
        last_line = line + text.count("\n", m.start(), arg_end)
        if not any(l in lines_wanted for l in range(line - 1, last_line + 2)):
            continue
        target = text[m.end():targ_end - 1].strip()
        if not target.endswith("*"):
            continue
        inner = strip_to_number(text[targ_end + 1:arg_end - 1])
        new = None
        vec = vector_of(inner)
        if vec:
            whole = f"{vec[0]}{vec[1]}data"
            new = whole if re.fullmatch(r"void\s*\*", target) else f"static_cast<{target}>({whole})"
        else:
            parts = split_plus(inner)
            if parts and vector_of(parts[0]):
                v, arrow = vector_of(parts[0])
                new = f"reinterpret_cast<{target}>({bytes_of(v, arrow)} + {parts[1]})"
        if new is None:
            continue
        out.append(text[pos:m.start()])
        out.append(new)
        pos = arg_end
        edits += 1
    out.append(text[pos:])
    return "".join(out), edits


def rewrite_line(line: str) -> str:
    # E = <to number>(p);
    m = re.match(r"^(\s*" + VEC + r"\s*=\s*)(.*);(\s*(?://.*)?)$", line)
    if m:
        value = m[2].strip()
        stripped = strip_to_number(value)
        if stripped != value:
            line = f"{m[1]}{stripped};{m[3]}"
        line = re.sub(r"test::scene::SceneAt\(", "test::scene::ScenePtr(", line)
    line = re.sub(r"\bWords\((" + VEC + r")\)", lambda k: k[1][:-len("data")] + "Words()", line)
    line = re.sub(r"(?<![\w:.>])(?:Ptr|Pointer|AsPointer<void>|AsPointer)\((" + VEC + r")\)", r"\1", line)
    line = re.sub(r"(?<![\w:.>])(?:AsPointer|As)<([^<>()]+)>\((" + VEC + r")\)", r"static_cast<\1*>(\2)", line)
    return line


ESCAPE_USE = re.compile(r"'void \*(?:const )?': unknown size|from 'void \*(?:const )?' to '(?:const )?uint|"
                        r"cannot convert argument \d+ from 'void \*(?:const )?' to '(?:const )?(?:uint|std::uint)|"
                        r"pointer can only be subtracted|'static_cast': cannot convert from 'void \*")
ESCAPE_SET = re.compile(r"'=': cannot convert from '(?:const )?(?:uint32_t|uintptr_t|int|unsigned int)' to 'void \*'")


# For the escape pass: a plain access path (a.b->c[i].data), whole.
PATH = r"(?<![\w.>:])(?:\(\*?\w+\)|\*?\w+)(?:(?:\.|->)\w+|\[[^\[\]]*\])*(?:\.|->)data\b"


def escape_line(line: str, message: str) -> str:
    if ESCAPE_SET.search(message):
        m = re.match(r"^(\s*" + PATH + r"\s*=\s*)(.*);(\s*(?://.*)?)$", line)
        if m and "?" not in m[2]:
            return f"{m[1]}reinterpret_cast<void*>({m[2].strip()});{m[3]}"
        return line
    if ESCAPE_USE.search(message):
        # static_cast<std::uintptr_t>(E...) of an address: the cast itself
        line = re.sub(r"static_cast<std::uint(?:ptr|32)_t>\((" + PATH + r")(?!\s*=[^=])",
                      r"reinterpret_cast<std::uintptr_t>(\1", line)
        return re.sub(r"(?<!reinterpret_cast<std::uintptr_t>\()(" + PATH + r")(?!\s*(?:=[^=]|\+=|-=))",
                      r"reinterpret_cast<std::uintptr_t>(\1)", line)
    return line


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("errors")
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--escape", action="store_true", help="the second pass (see above)")
    args = ap.parse_args()
    wanted = collections.defaultdict(set)
    messages = collections.defaultdict(str)
    for raw in pathlib.Path(args.errors).read_text(encoding="utf-8", errors="replace").splitlines():
        m = ERROR.match(raw.strip())
        if m:
            path = ROOT / "src" / m[1].replace("\\", "/")
            wanted[path].add(int(m[2]))
            messages[path, int(m[2])] += raw
    if args.escape:
        total = 0
        for path, lines in sorted(wanted.items()):
            split = path.read_text(encoding="utf-8").split("\n")
            edits = 0
            for number in sorted(lines):
                changed = escape_line(split[number - 1], messages[path, number])
                if changed != split[number - 1]:
                    split[number - 1] = changed
                    edits += 1
            if edits:
                total += edits
                print(f"{path.relative_to(ROOT)}: {edits}")
                if args.write:
                    path.write_bytes("\n".join(split).encode("utf-8"))
        print(f"{total} edit(s)")
        return 0
    total = 0
    for path, lines in sorted(wanted.items()):
        text = path.read_text(encoding="utf-8")
        new, edits = rewrite_casts(text, lines)
        split = new.split("\n")
        for number in sorted(lines):
            for n in (number - 1, number, number + 1):
                if 0 < n <= len(split):
                    changed = rewrite_line(split[n - 1])
                    if changed != split[n - 1]:
                        split[n - 1] = changed
                        edits += 1
        new = "\n".join(split)
        if new != text:
            total += edits
            print(f"{path.relative_to(ROOT)}: {edits}")
            if args.write:
                path.write_bytes(new.encode("utf-8"))
    print(f"{total} edit(s){'' if args.write else ' (dry run; --write to apply)'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
