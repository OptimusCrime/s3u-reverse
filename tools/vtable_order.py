#!/usr/bin/env python3
"""Do the compiler's vtables have the original's slots, in the original's order?

For every real C++ virtual class (`tools/idiomatic.py --virtual`, C++ names
from `tools/class_data.py`'s CPP_CLASSES; docs/virtual_classes_plan.md,
section 5) this reads the vtable the compiler made in the direct build
(s3re.map for the names, s3re.exe for the slots) and compares it with the
class's vtable in S3.EXE (re/classes.json), slot by slot. Classes with several
vtables are matched by the subobject's offset (the complete object locator
before each table), so a missing or misplaced base shows up too.

A slot passes for one of these reasons, which are counted apart:

  same       both are `_purecall`; or slot function 0 is this class's
             deleting destructor on both sides (`??_G`/`??_E`: any
             `*scalar_deleting_destructor*` name in re/functions.csv, because
             the original shares one between classes)
  name       re/functions.csv's method name is the member's name, and the
             member is the same class's (or our class's own): a base's function
             of that name is an override left out, which is a failure
  comment    the names differ or say nothing (`NoOp`, `Folded_*`, a function
             in several slots), but the declaration of the member (or the one
             it overrides) names this original address in its comment
             (`// slot 7: 0x55ca80`). This rests on the comment.

Failures: another number of slots, another subobject offset, a name that
belongs to another member, a comment with another slot number, a pure slot on
one side only, another class's deleting destructor.

Undecided (listed, never counted as passed; exit code 1 with --strict): the
original's function doesn't tell which member it is (a shared or unnamed
function) and no comment names its address, or the linker folded several of
our functions into one address with different names. Cure: put the address in
the declaration's comment after checking it.

What it can't see: signatures (another number of arguments is a compile error
or a crash in the tests, not an order), and a slot whose function only the
comment identifies, when that comment is wrong.

Usage: python tools/vtable_order.py check [--strict] [--list] [--exe s3re.exe] [CLASS ...]
       python tools/vtable_order.py self-test   deliberately wrong tables must fail
"""

from __future__ import annotations

import argparse
import collections
import ctypes
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import class_data  # noqa: E402
import idiomatic  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXE = "build/x86-direct/bin/Release/s3re.exe"
SOURCES = "src/s3re"
MAP_LINE = re.compile(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s")
THUNK_SUFFIX = re.compile(r"_sub[0-9a-f]+(_thunk)?$|_thunk$")
UNNAMED = re.compile(r"^vf[0-9a-f]+$", re.I)
PURE = "_purecall"
DELETING = "scalar_deleting_destructor"


# ---------------------------------------------------------------- template instances

def undecorated(symbol):
    """"ns::Class<ns::T>::member" of a decorated name (dbghelp's
    UnDecorateSymbolName, name only)."""
    buffer = ctypes.create_string_buffer(8192)
    if not ctypes.windll.dbghelp.UnDecorateSymbolName(symbol.encode("latin-1"), buffer, len(buffer), 0x1000):
        return symbol
    return buffer.value.decode("latin-1")


def type_key(cpp):
    """A template instance's C++ type, written the same way from CPP_CLASSES and
    from an undecorated name: "s3re::watcom::WCValSList<bool>"."""
    text = re.sub(r"\b(struct|class|enum|const) |std::", "", cpp).replace("unsigned int", "unsigned")
    text = text.replace("uint32_t", "unsigned").replace("int32_t", "int")
    return re.sub(r"(?<![\w>])::|\s+(?=[*,>&])|(?<=[,<>*])\s+", "", text).strip()


def split_member(name):
    """("ns::Class<T>", "member") at the last `::` outside template arguments."""
    depth = 0
    for k in range(len(name) - 1, 0, -1):
        depth += (name[k] == ">") - (name[k] == "<")
        if depth == 0 and name[k - 1:k + 1] == "::":
            return name[:k - 1], name[k + 1:]
    return "", name


def class_key(cpp):
    """The key of a class from CPP_CLASSES: "Class@ns@@", for a template
    instance its type_key."""
    return type_key(cpp) if "<" in cpp else "@".join(reversed(cpp.strip(":").split("::"))) + "@@"


# ---------------------------------------------------------------- our program

class Program:
    """The direct build's symbols and data."""

    def __init__(self, exe):
        with open(exe, "rb") as f:
            self.image = f.read()
        pe = struct.unpack_from("<I", self.image, 0x3C)[0]
        count, optional = struct.unpack_from("<H", self.image, pe + 6)[0], struct.unpack_from("<H", self.image, pe + 20)[0]
        self.base = struct.unpack_from("<I", self.image, pe + 24 + 28)[0]
        self.sections = []
        for k in range(count):
            at = pe + 24 + optional + 40 * k
            size, address, raw_size, raw = struct.unpack_from("<IIII", self.image, at + 8)
            code = bool(struct.unpack_from("<I", self.image, at + 36)[0] & 0x20000000)
            self.sections.append((address, max(size, raw_size), raw_size, raw, code))
        map_path = os.path.splitext(exe)[0] + ".map"
        if os.path.getmtime(map_path) > os.path.getmtime(exe) + 60 or os.path.getmtime(exe) > os.path.getmtime(map_path) + 60:
            sys.exit(f"vtable_order: {map_path} and {exe} are not from the same link")
        self.names = collections.defaultdict(list)   # address -> names
        self.vtables = collections.defaultdict(list)  # "Class@ns@@" -> addresses
        with open(map_path, encoding="latin-1") as f:
            for line in f:
                m = MAP_LINE.match(line)
                if not m:
                    continue
                name, address = m[1], int(m[2], 16)
                self.names[address].append(name)
                if name.startswith("??_7?$"):
                    self.vtables[type_key(split_member(undecorated(name))[0])].append(address)
                elif name.startswith("??_7") and "@@6B" in name:
                    self.vtables[name[4:name.index("@@6B") + 2]].append(address)

    def section(self, address):
        for start, size, raw_size, raw, code in self.sections:
            if start <= address - self.base < start + size:
                return start, raw_size, raw, code
        return None

    def is_code(self, address):
        found = self.section(address)
        return found is not None and found[3]

    def word(self, address):
        found = self.section(address)
        if found is None or address - self.base - found[0] + 4 > found[1]:
            return 0
        return struct.unpack_from("<I", self.image, found[2] + address - self.base - found[0])[0]

    def object_offset(self, vtable):
        """The subobject offset in the complete object locator (vtable[-1])."""
        return self.word(self.word(vtable - 4) + 4)

    def slots(self, vtable, count):
        """`count` slots and whatever code pointers follow directly."""
        words = [self.word(vtable + 4 * k) for k in range(count)]
        while self.is_code(self.word(vtable + 4 * len(words))) and vtable + 4 * len(words) not in self.names:
            words.append(self.word(vtable + 4 * len(words)))
        return [self.names.get(w, [f"?? 0x{w:x}"]) if self.is_code(w) else [] for w in words]


# windows.h turns these method names into others (they are declared without the A).
WINDOWS_MACROS = {"DispatchMessageA": "DispatchMessage", "PostMessageA": "PostMessage"}


def member_of(symbol):
    """(method, "Class@ns@@") of a member function's decorated name; the
    deleting destructors as (DELETING, class)."""
    if symbol in ("__purecall", "_purecall"):
        return PURE, None
    if re.match(r"^\?(\?_[EG]|\w+@)\?\$", symbol):
        instance, method = split_member(undecorated(symbol))
        return DELETING if "deleting destructor" in method else method, type_key(instance)
    m = re.match(r"^\?\?_[EG](.+?@@)", symbol)
    if m:
        return DELETING, m[1]
    m = re.match(r"^\?(\w+)@(.+?@@)", symbol)
    return (WINDOWS_MACROS.get(m[1], m[1]), m[2]) if m else (symbol, None)


# ---------------------------------------------------------------- our declarations

class Declarations:
    """The virtual functions of our classes with the comments on them."""

    def __init__(self):
        self.classes = {}  # "Class@ns@@" -> (bases, {method: comment})
        for folder, _, files in os.walk(os.path.join(ROOT, SOURCES)):
            for name in files:
                if name.endswith(".h"):
                    with open(os.path.join(folder, name), encoding="utf-8") as f:
                        self.scan(f.read())

    def scan(self, text):
        if "virtual " not in text and "override" not in text:
            return
        code = re.sub(r"//[^\n]*|\"[^\"\n]*\"|'[^'\n]*'|/\*.*?\*/", lambda c: re.sub(r"[^\n]", " ", c[0]), text, flags=re.S)
        for m in re.finditer(r"^(?:struct|class) (\w+)(?: final)?(?:\s*:\s*([^{;]+?))?\s*\{", text, re.M):
            space = self.namespace_at(code, m.start())
            end = text.find("\n}", m.end())
            listed = re.sub(r"<[^<>]*(<[^<>]*>[^<>]*)*>", "", m[2] or "")
            bases = [re.sub(r"^(public|virtual|\s)+", "", b).strip().split("::")[-1] for b in listed.split(",") if b.strip()]
            key = "@".join([m[1], *reversed([s for s in space.split("::") if s])]) + "@@"
            self.classes[key] = (bases, self.members(text[m.end():end]))

    @staticmethod
    def namespace_at(code, position):
        """The namespaces open at `position` (`code`: the text without comments
        and strings, same length)."""
        stack = []
        for m in re.finditer(r"(?:namespace\s+([\w:]+)\s*)?\{|\}", code[:position]):
            if m[0] == "}":
                stack.pop()
            else:
                stack.append(m[1])
        return "::".join(name for name in stack if name)

    @staticmethod
    def members(body):
        found, before, previous, open_declaration = {}, "", "", None
        for line in body.split("\n"):
            code, _, comment = line.partition("//")
            if not code.strip() and open_declaration is None:
                before = before + comment + "\n" if comment else ""
                continue
            if open_declaration is None:
                m = re.search(r"([~\w]+)\(", code)
                if not m or ("virtual " not in code and "override" not in code and not code.rstrip().endswith(",")):
                    before = ""
                    continue
                open_declaration = [DELETING if m[1].startswith("~") else m[1], code, comment]
            else:
                open_declaration[1] += code
                open_declaration[2] += comment
            if ";" in code or "}" in code:
                method, declaration, own = open_declaration
                if "virtual " in declaration or "override" in declaration:
                    comment = own if "0x" in own or "slot" in own else before + own
                    if "the same" in comment:
                        comment += " " + " ".join(re.findall(r"0x[0-9a-f]+", previous))
                    found[method] = previous = comment
                before, open_declaration = "", None
        return found

    def base_keys(self, key):
        for base in self.classes.get(key, ([], {}))[0]:
            found = [k for k in self.classes if k.split("@")[0] == base]
            yield from found
            for k in found:
                yield from self.base_keys(k)

    def comments(self, key, method):
        """The comments on `method` in the class and, nearest first, its bases."""
        if "<" in key:  # an instance: its template's
            key = class_key(key.partition("<")[0])
        return [self.classes[k][1][method] for k in [key, *self.base_keys(key)]
                if k in self.classes and method in self.classes[k][1]]


# ---------------------------------------------------------------- the comparison

class Original:
    def __init__(self):
        with open(os.path.join(ROOT, "re/classes.json"), encoding="utf-8") as f:
            self.classes = {c["name"]: c for c in json.load(f)["classes"]}
        with open(os.path.join(ROOT, "re/functions.csv"), encoding="utf-8") as f:
            self.names = {int(r["address"], 16): r["name"] for r in csv.DictReader(f)}
        self.places = collections.defaultdict(set)  # function -> slot numbers it is in
        for c in self.classes.values():
            for v in c["vtables"]:
                for k, address in enumerate(v["slots"]):
                    self.places[int(address, 16)].add(k)

    def method(self, address):
        """(owner class or "", method) of a slot function."""
        owner, _, method = self.names.get(address, "").rpartition("::")
        return owner, THUNK_SUFFIX.sub("", method)

    def identifies(self, address, class_name):
        """Whether the original's name says which member of the class it is."""
        owner, method = self.method(address)
        family = {class_name, *self.classes[class_name]["bases"]}
        return owner in family and not UNNAMED.match(method) and len(self.places[address]) == 1


def slot_verdict(original, declarations, class_name, key, k, address, symbols):
    """("same"|"name"|"comment"|"undecided"|"FAIL", why) for one slot."""
    if not symbols:
        return "FAIL", "no function there in our vtable"
    owner, theirs = original.method(address)
    members = {member_of(s) for s in symbols}
    methods = {m for m, _ in members}
    ours = "/".join(sorted(methods))
    if theirs == PURE or PURE in methods:
        return ("same", "") if theirs == PURE and methods == {PURE} else ("FAIL", f"{theirs or '?'} against {ours}")
    if DELETING in theirs or DELETING in methods:
        if DELETING in methods and (DELETING, key) not in members:
            return "FAIL", f"the deleting destructor of another class: {symbols[0]}"
        if not DELETING in theirs:
            if original.identifies(address, class_name):
                return "FAIL", f"{owner}::{theirs} against our deleting destructor"
            return "undecided", f"0x{address:x} {theirs} against our deleting destructor"
        if DELETING not in methods:
            return "FAIL", f"the deleting destructor against {ours}"
        return "same", ""
    if len(methods) > 1:
        return "undecided", f"folded by the linker: {', '.join(symbols[:4])}"
    method, declaring = next(iter(members))
    comments = declarations.comments(declaring, method) if declaring else []
    for text in comments:
        numbers = {int(n) for n in re.findall(r"\bslot (\d+)", text)}
        if numbers and k not in numbers:
            return "FAIL", f"{method} is in slot {k}, its comment says {sorted(numbers)}"
        if numbers and method == "Draw":
            break  # (CGameDrawThread's and CScreenElement's are two functions; Menus::CDrawThread has both)
    if theirs.lower() == method.lower():
        # The same name isn't enough: a class that doesn't declare its own
        # version inherits the base's function of that name.
        # (Our class's own function can't be such an inherited one: there the
        # original's name comes from another class, folded by the linker.)
        owners = {re.split(r"[@<]", c)[0] if "@@" in c else c.partition("<")[0].split("::")[-1] for _, c in members if c}
        listed = {a for text in comments[:1] for a in re.findall(r"0x[0-9a-f]+", text)}
        if owner.split("::")[-1].partition("<")[0] in owners or f"0x{address:x}" in listed or (method, key) in members:
            return "name", ""
        return "FAIL", f"0x{address:x} {owner}::{theirs}, ours is {'/'.join(sorted(owners))}'s (no override?)"
    if any(f"0x{address:x}" in re.findall(r"0x[0-9a-f]+", text) for text in comments):
        return "comment", f"0x{address:x} {theirs} = {method}"
    if original.identifies(address, class_name):
        return "FAIL", f"0x{address:x} {owner}::{theirs} against {method}"
    return "undecided", f"0x{address:x} {original.names.get(address, '(no name)')} against {method}"


def our_tables(program, key):
    """{subobject offset: vtable address}."""
    return {program.object_offset(address): address for address in program.vtables.get(key, [])}


def compare(original, declarations, class_name, key, tables):
    """[(verdict, place, why)] for {offset: [symbols of each slot]}."""
    results = []
    theirs = {v["object_offset"]: [int(a, 16) for a in v["slots"]] for v in original.classes[class_name]["vtables"]}
    if not tables:
        return [("undecided", class_name, "no vtable of it in the direct build (nothing constructs it there)")]
    for offset in sorted(set(theirs) | set(tables)):
        place = f"{class_name}+0x{offset:x}" if offset else class_name
        if offset not in tables or offset not in theirs:
            results.append(("FAIL", place, f"a vtable at this offset only in {'the original' if offset in theirs else 'our class'}"))
            continue
        slots, wanted = tables[offset], theirs[offset]
        if len(slots) != len(wanted):
            results.append(("FAIL", place, f"{len(slots)} slots, the original has {len(wanted)}"))
        for k, (address, symbols) in enumerate(zip(wanted, slots)):
            verdict, why = slot_verdict(original, declarations, class_name, key, k, address, symbols)
            results.append((verdict, f"{place} slot {k}", why))
    return results


def load(exe):
    program, original, declarations = Program(exe), Original(), Declarations()
    real = idiomatic.virtual_classes(idiomatic.working_tree(idiomatic.load_cache()))["realClasses"]
    missing = sorted(set(real) - set(class_data.CPP_CLASSES))
    if missing:
        sys.exit(f"vtable_order: no CPP_CLASSES entry in tools/class_data.py for {', '.join(missing)}")
    classes = {}
    for name in real:
        key = class_key(class_data.CPP_CLASSES[name][0])
        counts = {v["object_offset"]: len(v["slots"]) for v in original.classes[name]["vtables"]}
        tables = {offset: program.slots(address, counts.get(offset, 1)) for offset, address in our_tables(program, key).items()}
        classes[name] = (key, tables)
    return original, declarations, classes


def check(options):
    original, declarations, classes = load(options.exe)
    unknown = sorted(set(options.classes) - set(classes))
    if unknown:
        sys.exit(f"vtable_order: not a real class: {', '.join(unknown)}")
    count = collections.Counter()
    for name, (key, tables) in classes.items():
        if options.classes and name not in options.classes:
            continue
        for verdict, place, why in compare(original, declarations, name, key, tables):
            count[verdict] += 1
            if verdict in ("FAIL", "undecided") or (options.list and why):
                print(f"{verdict:9s} {place}: {why}")
    print(f"vtable_order: {len(options.classes or classes)} classes, {sum(count.values())} slots: "
          + ", ".join(f"{count[v]} {v}" for v in ("same", "name", "comment", "undecided", "FAIL")))
    return 1 if count["FAIL"] or (options.strict and count["undecided"]) else 0


def self_test(options):
    """Every deliberately wrong table must give a FAIL. Exchanged neighbours
    may only stay unnoticed where the comparison can't tell the two apart,
    which is allowed for slots with equal content or undecided ones."""
    original, declarations, classes = load(options.exe)
    tried, bad = collections.Counter(), []

    def failures(name, key, tables):
        return sum(verdict == "FAIL" for verdict, _, _ in compare(original, declarations, name, key, tables))

    def expect(kind, name, key, tables):
        tried[kind] += 1
        if not failures(name, key, tables):
            bad.append(f"{kind}: {name} passed")

    names = list(classes)
    for name, (key, tables) in classes.items():
        if failures(name, key, tables):
            bad.append(f"the real table of {name} fails already")
            continue
        for offset, slots in tables.items():
            def changed(new, at=offset):
                return {**tables, at: new}
            expect("one slot less", name, key, changed(slots[:-1]))
            expect("one slot more", name, key, changed(slots + [slots[-1]]))
            expect("another subobject offset", name, key, {(o + 4 if o == offset else o): s for o, s in tables.items()})
            after = names[names.index(name) + 1:] + names
            other = classes[next(n for n in after if n != name and classes[n][1].get(0))]
            if [member_of(s)[0] for s in slots[0]][0] == DELETING:
                expect("another class's deleting destructor", name, key, changed([other[1][0][0]] + slots[1:]))
            # An override left out: the base's function in the slot (2026-12-23,
            # CStaticFrame::Draw; the menus lost their pictures).
            for base in original.classes[name]["bases"]:
                inherited = classes.get(base, (None, {}))[1].get(offset, [])
                addresses = [next((v["slots"] for v in original.classes[c]["vtables"] if v["object_offset"] == offset), [])
                             for c in (name, base)]
                for k, (own, other) in enumerate(zip(*addresses)):
                    if k < len(inherited) and own != other and slots[k] != inherited[k] and member_of(slots[k][0])[0] != PURE:
                        verdict = slot_verdict(original, declarations, name, key, k, int(own, 16), inherited[k])[0]
                        tried[f"an override left out: {verdict}"] += 1
                        # "comment": the base's declaration names this address itself.
                        if verdict in ("same", "name"):
                            bad.append(f"an override left out: {name} slot {k} passed")
            for k in range(len(slots) - 1):
                if slots[k] == slots[k + 1]:
                    continue
                swapped = slots[:k] + [slots[k + 1], slots[k]] + slots[k + 2:]
                expect("neighbours exchanged", name, key, changed(swapped))
    for text in bad:
        print("NOT CAUGHT", text)
    print("vtable_order self-test: " + ", ".join(f"{n} x {kind}" for kind, n in tried.items())
          + (f"; {len(bad)} not caught" if bad else "; all caught"))
    return 1 if bad else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=("check", "self-test"))
    parser.add_argument("classes", nargs="*", metavar="CLASS")
    parser.add_argument("--strict", action="store_true", help="undecided slots fail too")
    parser.add_argument("--list", action="store_true", help="also print the slots decided by a comment")
    parser.add_argument("--exe", default=os.path.join(ROOT, EXE))
    options = parser.parse_args()
    return (check if options.command == "check" else self_test)(options)


if __name__ == "__main__":
    sys.exit(main())
