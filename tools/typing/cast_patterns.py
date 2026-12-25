#!/usr/bin/env python3
"""What the remaining stage 4 items are, grouped by pattern (read-only).

Uses tools/idiomatic.py's own detection (`places`) on the hand-written game
code, then classifies every item:

  cast     by what is cast (self, a parameter, a field read, a call's
           result, pointer arithmetic, an address number, a function, ...),
           by target type (to a number, to a function type, to bytes, to a
           class pointer), and by the declaration it comes from (the field
           or the parameter whose type would remove it);
  untyped  by the type of the object parameter;
  called   by the hand-written function type.

It also counts the functions with exactly one item left (the cheapest
wins), by pattern. Text-based, like idiomatic.py: the counts are estimates
for ranking sweeps, not proofs.

  python tools/typing/cast_patterns.py                 # summary
  python tools/typing/cast_patterns.py --show PATTERN  # the places of one pattern
  python tools/typing/cast_patterns.py --roots N       # top N root declarations
  python tools/typing/cast_patterns.py --area AREA     # only one area
"""
from __future__ import annotations

import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import idiomatic  # noqa: E402

CAST_AT = re.compile(r"\breinterpret_cast\s*<")
IDENT = re.compile(r"^[A-Za-z_]\w*$")
NUMBER_TYPES = re.compile(r"^(?:const\s+)?(?:std::)?(?:u?int(?:8|16|32|64|ptr)_t|unsigned|int|long|DWORD|ULONG_PTR|UINT_PTR|LONG_PTR|WPARAM|LPARAM)$")
BYTE_TYPES = re.compile(r"^(?:const\s+)?(?:std::)?(?:uint8_t|int8_t|char|unsigned char|BYTE)\s*(?:const\s*)?\*$")
SELF_NAMES = {"self", "this", "selfArg", "selfAddress", "object"}


def balanced(text: str, i: int, open_: str, close: str) -> int:
    """Index after the bracket that closes the one at text[i]."""
    depth = 0
    while i < len(text):
        c = text[i]
        if c == open_:
            depth += 1
        elif c == close:
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return len(text)


def angle_end(text: str, i: int) -> int:
    """text[i] is '<': index after its '>' (template brackets, parentheses skipped)."""
    depth = 0
    while i < len(text):
        c = text[i]
        if c == "<":
            depth += 1
        elif c == ">":
            depth -= 1
            if depth == 0:
                return i + 1
        elif c == "(":
            i = balanced(text, i, "(", ")") - 1
        i += 1
    return len(text)


CALLEE = re.compile(r"(?:S3RE_CALL\w*\s*\(\s*[\w:]+\s*,\s*([\w:]+)[^()]*\)|([\w:~]+(?:\s*(?:->|\.)\s*\w+)*))\s*(?:<[^;()]*>)?\s*$")


def enclosing_call(code: str, at: int) -> str:
    """'Function#argument' when the expression at `at` is a whole argument of a call."""
    depth, commas, i = 0, 0, at - 1
    while i >= 0 and at - i < 3000:
        c = code[i]
        if c in ")]}":
            depth += 1
        elif c in "[{":
            if depth == 0:
                return ""
            depth -= 1
        elif c == "(":
            if depth == 0:
                between = code[i + 1:at].strip()
                if between and not between.endswith(","):
                    return ""
                m = CALLEE.search(code[max(0, i - 200):i])
                if not m:
                    return ""
                name = m[1] or m[2]
                name = re.split(r"->|\.", name)[-1].strip()
                if name in ("if", "while", "for", "switch", "return", "sizeof") or name.endswith("_cast"):
                    return ""
                return f"{name}#{commas}"
            depth -= 1
        elif c == "," and depth == 0:
            commas += 1
        elif c in ";" and depth == 0:
            return ""
        i -= 1
    return ""


def casts_in(code: str, offset: int):
    """(target type, operand, call argument) of every reinterpret_cast starting on the line at offset."""
    end_of_line = code.find("\n", offset)
    end_of_line = len(code) if end_of_line < 0 else end_of_line
    for m in CAST_AT.finditer(code, offset, end_of_line):
        lt = m.end() - 1
        gt = angle_end(code, lt)
        target = " ".join(code[lt + 1:gt - 1].split())
        j = gt
        while j < len(code) and code[j].isspace():
            j += 1
        if j < len(code) and code[j] == "(":
            close = balanced(code, j, "(", ")")
            operand = " ".join(code[j + 1:close - 1].split())
        else:
            operand = ""
        yield target, operand, enclosing_call(code, m.start())


def strip_parens(e: str) -> str:
    while e.startswith("(") and balanced(e, 0, "(", ")") == len(e):
        e = e[1:-1].strip()
    return e


def top_level(e: str, chars: str) -> bool:
    depth = 0
    for i, c in enumerate(e):
        if c in "([{":
            depth += 1
        elif c in ")]}":
            depth -= 1
        elif depth == 0 and c in chars:
            # not '->' and not unary at the start
            if c == "-" and i + 1 < len(e) and e[i + 1] == ">":
                continue
            if c == "-" and e[i - 1:i] == "-":
                continue
            if i == 0:
                continue
            return True
    return False


def target_kind(target: str) -> str:
    t = target.replace(" ", "")
    if NUMBER_TYPES.match(target):
        return "to number"
    if "(*)" in t or "(__" in t or re.search(r"(?:Fn|Function|Proc|Member\d*|Callback|Handler)\b", target) and "*" not in t:
        return "to function type"
    if BYTE_TYPES.match(target):
        return "to bytes"
    if t.rstrip("*").rstrip("const").endswith(("void", "void*")) or t in ("void*", "constvoid*", "void**", "void*const*", "constvoid**"):
        return "to void*"
    if t.endswith("&"):
        return "to reference"
    return "to class pointer"


def operand_kind(operand: str, params: dict) -> tuple[str, str]:
    """(kind, root declaration) of what is cast."""
    e = strip_parens(operand)
    if not e:
        return "other", ""
    if re.match(r"^(?:0x[0-9a-fA-F]+|\d+)u?l?$", e) or re.match(r"^k[A-Z]\w*$", e) or re.match(r"^static_cast<[^>]*>\((?:0x[0-9a-fA-F]+|\d+|k[A-Z]\w*)u?\)$", e):
        return "address number", e
    if "S3RE_CALL" in e or "S3RE_CODE" in e:
        return "function address", ""
    if e.startswith(("reinterpret_cast", "static_cast", "const_cast")):
        inner = re.sub(r"^\w+_cast<", "", e)
        if CAST_AT.match(e):
            return "cast of a cast", ""
        return "cast of a static_cast", ""
    if e.startswith("&"):
        rest = e[1:].strip()
        if re.match(r"^\w+$", rest):
            return ("address of self" if rest in SELF_NAMES else "address of a variable/function"), rest
        m = re.search(r"(?:->|\.)(\w+)(?:\[[^\]]*\])*$", rest)
        if m:
            return "address of a field", m[1]
        return "address of an element/other", ""
    if top_level(e, "+-"):
        base = re.split(r"\s*[+-]\s*", e, 1)[0]
        return "pointer arithmetic", root_of(base, params)[1]
    if IDENT.match(e):
        if e in SELF_NAMES:
            return "self", params.get(e, "?")
        if e in params:
            return "parameter", f"{e}: {params[e]}"
        if e.startswith("g_"):
            return "global", e
        if re.match(r"^[A-Z]\w*$", e) and not e.isupper():
            return "function name", e
        return "local", e
    if e.endswith(")") and re.match(r"^[\w:<>,\s\*]+(?:\.|->)?\w*\s*\(", e) or re.search(r"(?:->|\.)\w+\(\)$", e) or e.endswith(".get()"):
        name = re.findall(r"([\w]+)\s*\(", e)
        return "call result", name[-1] if name else ""
    if e.startswith("*"):
        return "dereference", ""
    m = re.search(r"(?:->|\.)(\w+)$", e)
    if m:
        return "field read", m[1]
    if e.endswith("]"):
        m = re.match(r"^(.*?)\[", e)
        base = m[1] if m else e
        r = re.search(r"(\w+)$", base)
        return "element", r[1] if r else ""
    return "other", ""


def root_of(base: str, params: dict) -> tuple[str, str]:
    base = strip_parens(base.strip())
    if base.startswith(("reinterpret_cast", "static_cast")):
        inner = re.search(r">\s*\((.*)\)$", base)
        if inner:
            return root_of(inner[1], params)
    if IDENT.match(base):
        if base in params:
            return "parameter", f"{base}: {params[base]}"
        return "local", base
    m = re.search(r"(?:->|\.)(\w+)$", base)
    if m:
        return "field", m[1]
    return "other", base[:40]


def parameters(header: str) -> dict:
    """name -> type of the parameters in a function's head."""
    m = re.search(r"\((.*)\)\s*(?:const\s*)?(?:noexcept\s*)?$", header.strip())
    if not m:
        return {}
    out = {}
    for part in re.split(r",(?![^<]*>)", m[1]):
        part = part.split("=")[0].strip()
        pm = re.match(r"^(.*?[\s\*&])(\w+)$", part)
        if pm:
            out[pm[2]] = " ".join(pm[1].split())
    return out


def items():
    """One dict per item of the hand-written game code."""
    for folder, _, names in os.walk(os.path.join(ROOT, idiomatic.SOURCE)):
        for name in names:
            path = os.path.join(folder, name)
            rel = os.path.relpath(path, ROOT).replace("\\", "/")
            area = idiomatic.area_of(rel)
            if not area:
                continue
            text = open(path, encoding="utf-8").read().replace("\r\n", "\n")
            if idiomatic.is_generated(text):
                continue
            found, ranges = idiomatic.places(text)
            code = idiomatic.code_only(idiomatic.without_tests(text))
            lines = code.split("\n")
            starts = [0]
            for line in lines:
                starts.append(starts[-1] + len(line) + 1)
            per_line = collections.Counter()
            for metric, number in found:
                if metric != "exception":  # documented exceptions (idiomatic.EXCEPTION_HELPERS) are not work left
                    per_line[(metric, number)] += 1
            func_of = {}
            for index, (a, b) in enumerate(ranges):
                for n in range(a + 1, b + 2):
                    func_of[n] = index
            heads = []
            for a, b in ranges:
                heads.append(" ".join(lines[a:b + 1]).split("{", 1)[0])
            for (metric, number), count in sorted(per_line.items(), key=lambda kv: kv[0][1]):
                fi = func_of.get(number)
                head = heads[fi] if fi is not None else ""
                params = parameters(head)
                base = {"file": rel, "area": area, "line": number, "metric": metric,
                        "function": (rel, fi), "head": head.strip()[:120],
                        "text": text.split("\n")[number - 1].strip()[:160]}
                if metric == "cast":
                    casts = list(casts_in(code, starts[number - 1]))
                    for k in range(count):
                        if k < len(casts):
                            target, operand, argument = casts[k]
                            kind, root = operand_kind(operand, params)
                            yield {**base, "target": target, "tkind": target_kind(target),
                                   "operand": operand[:100], "kind": kind, "root": root, "argument": argument}
                        else:  # a call of a file's to-number helper
                            yield {**base, "target": "", "tkind": "to number", "operand": "",
                                   "kind": "to-number helper call", "root": ""}
                elif metric == "untyped":
                    self_type = re.search(r"\((?:const\s+)?(void\s*\*|(?:std::)?uint(?:32|ptr)_t)", head)
                    yield {**base, "kind": "untyped " + (self_type[1].replace(" ", "") if self_type else "?"), "root": head.strip()[:80],
                           "tkind": "", "target": ""}
                elif metric == "called":
                    for _ in range(count):
                        m = re.search(r"S3RE_CALL_AS\s*\([^,]*,\s*([\w:]+)\s*,\s*([\w:<>]+)", code.split("\n")[number - 1])
                        yield {**base, "kind": "S3RE_CALL_AS", "root": m[2] if m else "?", "tkind": "", "target": ""}
                else:
                    for _ in range(count):
                        yield {**base, "kind": "table slot", "root": "", "tkind": "", "target": ""}


# Families: what a sweep would work on; the first that matches wins.
FAMILIES = [
    ("address-call helper (calls an address it is given)",
     lambda i: i["metric"] == "cast" and i["tkind"] == "to function type" and i["kind"] in ("parameter", "cast of a static_cast", "local")),
    ("pointer-to-number helper (Address/Word/Addr) and its calls",
     lambda i: i["kind"] == "to-number helper call" or (i["kind"] == "parameter" and i["tkind"] == "to number"
                                                       and re.match(r"^(?:inline\s+)?(?:static\s+)?(?:std::)?\w+\s+\w+\(const void\* \w+\)$", i["head"]))),
    ("MSVC 6 string allocator byte from a register", lambda i: re.search(r"allocator", i["text"])),
    ("virtual base table (vbtable) read", lambda i: re.search(r"vbtable|vbptr|vbase", i["text"], re.I)),
    ("view cast to a ...Virtuals struct", lambda i: re.search(r"Virtuals?[&*]*\s*>|Virtual\(\)", i["text"])),
    ("vtable word stored or read as a number", lambda i: re.search(r"vtables::k|vtable", i["text"])),
    ("return address / stack slot (_AddressOfReturnAddress)", lambda i: re.search(r"_AddressOf|S3RE_RETURN_ADDRESS|ReturnAddress|stack slot", i["text"])),
    ("Win32 / COM / CRT API argument", lambda i: re.search(r"g_import|IID_|QueryInterface|lParam|wParam|LPARAM|WPARAM|HANDLE|HWND|HKEY|FormatMessage|SetWindowLong|GetProcAddress", i["text"])),
    ("hand-written function type (S3RE_CALL_AS)", lambda i: i["metric"] == "called"),
    ("vector element as bytes + index * size", lambda i: re.search(r"Bytes\(\)\s*\+|\.data\b|->data\b", i["text"])),
    ("containing object by offset (container_of)", lambda i: re.search(r"offsetof|[-+] k\w*(?:Offset|Part|ToWindow|ToMessage)", i["text"])),
    ("untyped self (void*/number object)", lambda i: i["metric"] == "untyped"),
    ("argument of a typed call (callee's parameter type)", lambda i: i.get("argument") and ("S3RE_CALL" in i["text"] or re.match(r"^[A-Z]", i["argument"]))),
    ("self cast to a class", lambda i: i["kind"] in ("self", "address of self")),
    ("address number", lambda i: i["kind"] == "address number"),
    ("function address as data", lambda i: i["kind"] in ("function address", "function name")),
    ("pointer arithmetic on bytes", lambda i: i["kind"] == "pointer arithmetic" or i["tkind"] == "to bytes"),
    ("pointer kept in a number (to number)", lambda i: i["tkind"] == "to number"),
    ("number turned back into a pointer", lambda i: i["kind"] in ("cast of a static_cast", "cast of a cast")),
    ("field read as another type", lambda i: i["kind"] in ("field read", "address of a field")),
    ("call result as another type", lambda i: i["kind"] == "call result"),
    ("parameter/local as another type", lambda i: i["kind"] in ("parameter", "local", "address of a variable/function")),
    ("table slot call", lambda i: i["metric"] == "table"),
    ("other", lambda i: True),
]


def family(item) -> str:
    for name, test in FAMILIES:
        if test(item):
            return name
    return "other"


def pattern(item) -> str:
    if item["metric"] == "cast":
        return f"{item['kind']} {item['tkind']}"
    return item["kind"]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--show", metavar="PATTERN", help="the places of one pattern ('all': every place)")
    parser.add_argument("--roots", type=int, default=30)
    parser.add_argument("--area")
    parser.add_argument("--targets", type=int, default=25)
    args = parser.parse_args()
    all_items = [i for i in items() if not args.area or i["area"] == args.area]
    if args.show:
        for i in all_items:
            if args.show == "all" or args.show in pattern(i) or args.show in family(i) or args.show == i.get("root"):
                print(f"{i['file']}:{i['line']}: [{pattern(i)} | {family(i)}] {i['text']}")
        return 0
    per_function = collections.defaultdict(list)
    for i in all_items:
        per_function[i["function"]].append(i)
    patterns = collections.Counter(pattern(i) for i in all_items)
    weight = collections.Counter()  # functions that only have this pattern
    single = collections.Counter()
    for function, its in per_function.items():
        kinds = {pattern(i) for i in its}
        if len(kinds) == 1:
            weight[next(iter(kinds))] += 1
        if len(its) == 1:
            single[pattern(its[0])] += 1
    print(f"{len(all_items)} items in {len(per_function)} functions "
          f"({sum(1 for f, its in per_function.items() if len(its) == 1)} with one item)\n")
    print(f"{'pattern':48}{'items':>7}{'only':>7}{'one':>6}   (only: functions with nothing else; one: with exactly this one item)")
    for p, n in patterns.most_common():
        print(f"{p:48}{n:>7}{weight[p]:>7}{single[p]:>6}")
    print("\nfamilies (first match wins):")
    fams = collections.Counter(family(i) for i in all_items)
    fam_only = collections.Counter()
    fam_single = collections.Counter()
    fam_areas = collections.defaultdict(collections.Counter)
    for function, its in per_function.items():
        names = {family(i) for i in its}
        if len(names) == 1:
            fam_only[next(iter(names))] += 1
            if len(its) == 1:
                fam_single[next(iter(names))] += 1
    for i in all_items:
        fam_areas[family(i)][i["area"]] += 1
    print(f"{'family':58}{'items':>6}{'only':>6}{'one':>6}  areas")
    for name, n in fams.most_common():
        areas = ", ".join(f"{a} {c}" for a, c in fam_areas[name].most_common(3))
        print(f"{name[:57]:58}{n:>6}{fam_only[name]:>6}{fam_single[name]:>6}  {areas}")
    print("\nby area and metric:")
    by_area = collections.Counter((i["area"], pattern(i).split(" to ")[0]) for i in all_items)
    for (area, p), n in by_area.most_common(40):
        print(f"  {area:12} {p:40} {n}")
    print("\ntarget types:")
    for t, n in collections.Counter(i["target"] for i in all_items if i["metric"] == "cast").most_common(args.targets):
        print(f"  {n:5}  {t}")
    print("\nroot declarations (field / parameter / local / call name) of casts:")
    roots = collections.Counter((i["kind"], i["root"]) for i in all_items if i["metric"] == "cast" and i["root"])
    funcs = collections.defaultdict(set)
    for i in all_items:
        if i["metric"] == "cast" and i["root"]:
            funcs[(i["kind"], i["root"])].add(i["function"])
    for (kind, root), n in roots.most_common(args.roots):
        print(f"  {n:5} {len(funcs[(kind, root)]):4}f  {kind:30} {root[:70]}")
    print("\ncasts that are a whole argument of a call, by callee and argument (self is #0):")
    arguments = collections.Counter(i["argument"] for i in all_items if i.get("argument"))
    print(f"  {sum(arguments.values())} casts in {len(arguments)} callee arguments; by callee:")
    callees = collections.Counter(i["argument"].split("#")[0] for i in all_items if i.get("argument"))
    for name, n in callees.most_common(args.roots):
        print(f"  {n:5}  {name}")
    print("\nhand-written function types (S3RE_CALL_AS):")
    for t, n in collections.Counter(i["root"] for i in all_items if i["metric"] == "called").most_common(15):
        print(f"  {n:5}  {t}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
