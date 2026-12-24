"""Compare two direct builds (s3re.exe + s3re.map) function by function.

    python tools/compare_builds.py <dir A> <dir B> [lines]

Lists every function whose instructions differ, with the first `lines`
(default 6) different lines, then those that differ only in the names of what
they call or read (a parameter's type changed). Addresses are shown as symbols,
the names of anonymous namespaces and moved data are ignored. About 6 s; no
build and no reference are needed (tools/code_diff.py compares with a saved one).
"""
import bisect
import difflib
import re
import struct
import sys

import capstone

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def plain(name):
    return re.sub(r"\?A0x[0-9a-f]{8}", "?A0x", name)


class Build:
    def __init__(self, folder):
        with open(folder + "/s3re.exe", "rb") as f:
            self.image = f.read()
        pe = struct.unpack_from("<I", self.image, 0x3C)[0]
        count, optional = struct.unpack_from("<H", self.image, pe + 6)[0], struct.unpack_from("<H", self.image, pe + 20)[0]
        base = struct.unpack_from("<I", self.image, pe + 52)[0]
        self.sections = []
        for i in range(count):
            size, address, raw_size, raw = struct.unpack_from("<4I", self.image, pe + 24 + optional + 40 * i + 8)
            self.sections.append((base + address, max(size, raw_size), raw))
        self.low = min(s[0] for s in self.sections)
        self.high = max(s[0] + s[1] for s in self.sections)
        self.symbols = {}
        with open(folder + "/s3re.map", encoding="utf-8", errors="replace") as f:
            for line in f:
                m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s", line)
                if m:
                    self.symbols.setdefault(int(m[2], 16), m[1])
        self.addresses = sorted(self.symbols)
        self.functions = {}
        for start, end in zip(self.addresses, self.addresses[1:]):
            name = plain(self.symbols[start])
            data = name.startswith("??_") or re.search(r"@@[23][A-Z]", name) or "CallStats" in name or "hooks@s3re" in name
            if name.startswith("?") and not data:
                self.functions.setdefault(name, (start, end))

    def read(self, start, end):
        for address, size, raw in self.sections:
            if address <= start < address + size:
                return self.image[raw + start - address:raw + end - address]
        return b""

    def instructions(self, start, end):
        def name(m):
            x = int(m[0], 16)
            if start <= x < end:
                return f"L{x - start:x}"
            if self.low <= x < self.high:
                known = plain(self.symbols.get(x, ""))
                return f"<{known}>" if known.startswith("?") else "DATA"
            return m[0]
        return [i.mnemonic + " " + re.sub(r"0x[0-9a-f]{6,8}\b", name, i.op_str)
                for i in MD.disasm(self.read(start, end), start) if i.mnemonic != "int3"]


def by_scope(names):
    """{name with its scopes, without the types: [decorated names]}"""
    groups = {}
    for name in names:
        groups.setdefault(name.split("@@")[0], []).append(name)
    return groups


def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    a, b = Build(sys.argv[1]), Build(sys.argv[2])
    lines = int(sys.argv[3]) if len(sys.argv) > 3 else 6
    changed, named = 0, []
    pairs = [(name, name) for name in set(a.functions) & set(b.functions)]
    gone, new = by_scope(set(a.functions) - set(b.functions)), by_scope(set(b.functions) - set(a.functions))
    resigned = [(gone[k][0], new[k][0]) for k in set(gone) & set(new) if len(gone[k]) == len(new[k]) == 1]
    for old, name in sorted(pairs + resigned, key=lambda p: p[1]):
        x, y = a.instructions(*a.functions[old]), b.instructions(*b.functions[name])
        if old != name:
            x, y = ([i.replace(old, "itself").replace(name, "itself") for i in side] for side in (x, y))
        if x == y:
            continue
        bare = [[re.sub(r"<.*?>|DATA", "S", i) for i in side] for side in (x, y)]
        if bare[0] == bare[1]:
            named.append((name, next((u, v) for u, v in zip(x, y) if u != v)))
            continue
        changed += 1
        diff = [i for i in difflib.unified_diff(x, y, lineterm="", n=0) if i[:1] in "+-" and i[:3] not in ("+++", "---")]
        print(f"== {'(signature) ' if old != name else ''}{name[:140]}: {len(x)}/{len(y)} instructions, {len(diff)} different lines")
        for i in diff[:lines]:
            print("     " + i[:150])
    for name, (u, v) in named:
        print(f"   name only: {name[:90]} | {u[:100]} -> {v[:100]}")
    print(f"{changed} functions with other instructions, {len(named)} with other names only; "
          f"{len(resigned)} compared across a changed signature; "
          f"{sum(map(len, gone.values())) - len(resigned)} gone, {sum(map(len, new.values())) - len(resigned)} new")
    paired = {n for p in resigned for n in p}
    for title, side in (("gone", gone), ("new", new)):
        for name in sorted(n for names in side.values() for n in names if n not in paired):
            print(f"   {title}: {name[:150]}")


if __name__ == "__main__":
    main()
