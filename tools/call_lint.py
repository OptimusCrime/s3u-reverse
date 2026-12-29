"""Checks the S3RE_CALL and S3RE_CODE sites (src/s3re/game/call.h; standalone
stage 3).

Every `S3RE_CALL(address, function)` and `S3RE_CODE(address, function)` must name a function that is
registered for that address: an argument of a registration macro
(`S3RE_FUNCTION`, `S3RE_HOST_CRT`, or any other `S3RE_*(0x..., ...)` macro
whose first argument is the address). `address` is a hex literal or a
named constant defined somewhere in src/ as `kName = 0x...`.

In the injected build a wrong pair would still call the right address
(and so pass every test), but the direct-call build would call the wrong
function: this lint is what keeps the two builds the same.

Also reports how many calls of original functions by address are left in
game code (the remaining work), with --left.

Usage:
  python tools/call_lint.py [--left] [--quiet] [--who ADDRESS ...]

--who lists, for each address, the registrations there (macro, the
identifiers among its arguments, file): which function an S3RE_CALL of
that address names.
Exit code 1 if a pair is wrong.
"""

from __future__ import annotations

import argparse
import collections
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src")

CALL_RE = re.compile(r"S3RE_(?:CALL(?:_AS|_TOOLED)?|CODE)\(\s*([^,()]+?)\s*,\s*([A-Za-z_][\w:]*)\s*[,)]")
REGISTRATION_RE = re.compile(r"\b(S3RE_(?!CODE\b|CALL\b|CALL_AS\b|CALL_TOOLED\b)[A-Z0-9_]+)\(\s*(0x[0-9a-fA-F]+)\s*,([^;]*?)\)\s*;", re.S)
CONSTANT_RE = re.compile(r"\b(k[A-Z]\w*)\s*=\s*(?:S3RE_CODE\(\s*)?(0x[0-9a-fA-F]+)\b")
# An empty function the linker shares between DebugLog and others: a call under
# another name is no DebugLog.
FOLDED_NO_OP = 0x00428720
IDENT_RE = re.compile(r"[A-Za-z_]\w*")
# Calls of an original by address that are left: a cast of a literal or a
# k-constant to a function type, immediately called.
LEFT_RE = re.compile(r"reinterpret_cast<[^<>]*(?:<[^<>]*>[^<>]*)*>\(\s*(?:0x[0-9a-fA-F]+|k[A-Z]\w*)\s*\)\s*\(")


def source_files():
    for folder, _dirs, files in os.walk(SRC):
        for name in files:
            if name.endswith((".cpp", ".h")):
                yield os.path.join(folder, name)


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def scan():
    """(texts without comments, address -> identifiers, constant -> addresses, address -> sites)."""
    texts = {}
    for path in source_files():
        with open(path, encoding="utf-8", errors="replace") as f:
            texts[path] = strip_comments(f.read())
    registered = collections.defaultdict(set)
    constants = collections.defaultdict(set)
    sites = collections.defaultdict(list)
    for path, text in texts.items():
        for m in REGISTRATION_RE.finditer(text):
            idents = IDENT_RE.findall(m.group(3))
            registered[int(m.group(2), 16)].update(idents)
            sites[int(m.group(2), 16)].append((m.group(1), idents, os.path.relpath(path, ROOT)))
        for m in CONSTANT_RE.finditer(text):
            constants[m.group(1)].add(int(m.group(2), 16))
    return texts, registered, constants, sites


def wrappers(sites):
    """The replacements registered with S3RE_TOOLED_FUNCTION (our tooling around the function)."""
    return {idents[-1] for macro, idents, _path in sites if macro.startswith("S3RE_TOOLED")}


def check(texts, registered, constants, sites):
    """(number of S3RE_CALL sites, list of errors)."""
    errors = []
    calls = 0
    for path, text in sorted(texts.items()):
        if path.endswith(os.path.join("game", "call.h")):
            continue
        own = collections.defaultdict(set)  # this file's constants
        for m in CONSTANT_RE.finditer(text):
            own[m.group(1)].add(int(m.group(2), 16))
        for m in CALL_RE.finditer(text):
            calls += 1
            line = text.count("\n", 0, m.start()) + 1
            where = f"{os.path.relpath(path, ROOT)}:{line}"
            address_text, function = m.group(1), m.group(2).split("::")[-1]
            if re.fullmatch(r"0x[0-9a-fA-F]+", address_text):
                addresses = {int(address_text, 16)}
            else:
                addresses = constants.get(address_text.split("::")[-1], set())
                if not addresses:
                    errors.append(f"{where}: S3RE_CALL address {address_text} is not a hex literal or a known constant")
                    continue
            if not any(function in registered.get(a, ()) for a in addresses):
                names = sorted(registered.get(next(iter(addresses)), ())) if len(addresses) == 1 else []
                hint = f" (registered there: {', '.join(names)})" if names else " (no registration at that address)"
                errors.append(f"{where}: S3RE_CALL({address_text}, {m.group(2)}): {function} is not registered "
                              f"for that address{hint}")
                continue
            # A constant of this name here, else of any file (then all must be wrapped).
            wrapped = [wrappers(sites.get(a, ())) for a in (own.get(address_text) or addresses)
                       if a != FOLDED_NO_OP]
            wrapper = set().union(*wrapped) if wrapped and all(wrapped) else set()
            if wrapper and function not in wrapper:
                errors.append(f"{where}: {function} skips our tooling in the direct build: call its wrapper "
                              f"{', '.join(sorted(wrapper))} (S3RE_CALL_TOOLED, game/call.h)")
    return calls, errors


def findings():
    """The errors, for inventory.py check."""
    return check(*scan())[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--left", action="store_true", help="count calls by address left in game code, by folder")
    parser.add_argument("--quiet", action="store_true", help="print only errors")
    parser.add_argument("--who", nargs="+", metavar="ADDRESS", help="list the registrations at these addresses")
    args = parser.parse_args()
    texts, registered, constants, sites = scan()

    if args.who:
        for text in args.who:
            address = int(text, 16)
            print(f"0x{address:08x}:")
            for macro, idents, path in sites.get(address, []):
                print(f"  {macro}({', '.join(idents)})  {path}")
            if address not in sites:
                print("  (no registration)")
        return 0

    calls, errors = check(texts, registered, constants, sites)
    for e in errors:
        print(e)
    if not args.quiet:
        print(f"call lint: {calls} S3RE_CALL site(s), {len(errors)} error(s)")

    if args.left:
        by_folder = collections.Counter()
        for path, text in texts.items():
            rel = os.path.relpath(path, os.path.join(SRC, "s3re")).replace(os.sep, "/")
            if rel.startswith(("test/", "tooling/", "host/")) or "/" not in rel and not rel.startswith("game"):
                continue
            n = len(LEFT_RE.findall(text))
            if n:
                by_folder[os.path.dirname(rel)] += n
        print("calls by address left (casts of an address to a function, called), by folder:")
        for folder, n in by_folder.most_common():
            print(f"  {folder:40s} {n:6d}")
        print(f"  {'total':40s} {sum(by_folder.values()):6d}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
