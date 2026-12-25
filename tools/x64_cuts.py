"""Places in the 64-bit program's code that cut an address to 32 bits.

    python tools/x64_cuts.py [folder-or-file filter...]

An explicit cast is silent in the compiler (the implicit ones are errors
there, tools/x64_survey.py), so they are searched here: only in the code the
direct build compiles, without tests. A line that is right as it is (a value
that is no address, a file offset, a Windows handle's 32 bits) says why in a
comment with `x64-ok`.

    python tools/x64_cuts.py --types [filter...]

The same with clang's knowledge of types (clang-query, part of Visual Studio;
2.5 minutes for everything, seconds with a filter): finds every cast to 32 bits
of a value whose type is made for addresses (std::uintptr_t, WPARAM, LPARAM,
...), also where the line does not show it. First run, 2026-12-25: an
exception's address posted from one thread to another was cut in three places.
"""
import concurrent.futures
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "s3re")
OFF = re.compile(r"#\s*if\s+S3RE_WITH_TESTS\b|#\s*ifndef\s+S3RE_DIRECT_CALLS\b|#\s*if\s+!\s*S3RE_64BIT\(\)|#\s*ifdef\s+S3RE_WITH_TESTS\b")
ON = re.compile(r"#\s*ifdef\s+S3RE_DIRECT_CALLS\b|#\s*if\s+S3RE_64BIT\(\)")
CUTS = [
    re.compile(r"static_cast<(?:std::)?u?int32_t>\(\s*(?:reinterpret_cast<std::uintptr_t>|std::uintptr_t)"),
    re.compile(r"reinterpret_cast<(?:std::)?u?int32_t>\("),
    re.compile(r"static_cast<(?:unsigned|int|DWORD|long|LONG)>\(\s*reinterpret_cast<std::uintptr_t>"),
    re.compile(r"\((?:DWORD|LONG|int|unsigned)\)\s*(?:self|this|&)"),
    re.compile(r"static_cast<(?:(?:std::)?u?int32_t|unsigned|DWORD)>\(\s*(?:host::|game::)?(?:ImageBase|VariableAddress|CallAddress)\("),
    re.compile(r"std::bit_cast<(?:std::)?u?int32_t>"),
]


def compiled_lines(path):
    """(number, line) of the lines the 64-bit build compiles."""
    stack = []  # True: this branch is compiled
    for number, line in enumerate(open(path, encoding="utf-8", errors="replace"), 1):
        text = line.strip()
        if text.startswith("#"):
            if re.match(r"#\s*if", text):
                stack.append([not OFF.match(text), bool(OFF.match(text) or ON.match(text))])
            elif re.match(r"#\s*else", text) and stack and stack[-1][1]:
                stack[-1][0] = not stack[-1][0]
            elif re.match(r"#\s*endif", text) and stack:
                stack.pop()
            continue
        if all(on for on, _ in stack):
            yield number, line.rstrip("\n")


ADDRESS_TYPES = ("std::uintptr_t", "std::intptr_t", "uintptr_t", "intptr_t", "WPARAM", "LPARAM", "LRESULT", "ULONG_PTR",
                 "LONG_PTR", "INT_PTR", "UINT_PTR", "DWORD_PTR")
NARROW_TYPES = ("unsigned int", "int", "unsigned long", "long")
# Folders of the game's code (the host and the tooling print addresses in their logs).
TYPED_FOLDERS = ("game/", "msvc6/", "watcom/", "thirdparty/")


def one_of(names):
    return "anyOf(" + ", ".join(f'asString("{name}")' for name in names) + ")"


def typed_cuts(filters):
    """The casts clang-query finds, as (file, line number)."""
    import x64_survey
    query = os.path.join(os.path.dirname(x64_survey.CLANG), "clang-query.exe")
    addresses = one_of([const + name for name in ADDRESS_TYPES for const in ("", "const ")])
    matcher = (f'match explicitCastExpr(isExpansionInFileMatching("s3re"), '
               f"hasType(hasCanonicalType({one_of(NARROW_TYPES)})), "
               f"hasSourceExpression(ignoringParenImpCasts(expr(hasType(qualType({addresses}))))))")
    flags = [f for f in x64_survey.FLAGS if not f.startswith(("/w", "/W", "/Zs", "/O"))] + x64_survey.CLANG_FLAGS[:2]
    folder = x64_survey.SOURCES
    flags += [f"/I{folder}", f"/I{os.path.dirname(folder)}"]
    names = [n for n in x64_survey.direct_sources() if not filters or any(f in n for f in filters)]
    parts = max(1, len(names) // 10)

    def search(files):
        run = subprocess.run([query, "-c", "set output diag", "-c", matcher, *[os.path.join(folder, n) for n in files],
                              "--", "--driver-mode=cl", *flags], capture_output=True, text=True, errors="replace")
        if "matches." not in run.stdout and "match." not in run.stdout:
            raise SystemExit("clang-query failed: " + (run.stdout + run.stderr)[:500])
        return re.findall(r"^(\S.*?)\((\d+),\d+\): note: .*binds here", run.stdout, re.M)

    found = set()
    with concurrent.futures.ThreadPoolExecutor(7) as pool:
        for hits in pool.map(search, [names[i::parts] for i in range(parts)]):
            found |= {(os.path.relpath(path, folder).replace("\\", "/"), int(number)) for path, number in hits}
    return sorted(hit for hit in found if hit[0].startswith(TYPED_FOLDERS))


def main_typed(filters):
    count = 0
    for name, number in typed_cuts(filters):
        lines = open(os.path.join(ROOT, name), encoding="utf-8").read().splitlines()
        if "x64-ok" not in lines[number - 1]:
            print(f"{name}:{number}: {lines[number - 1].strip()[:170]}")
            count += 1
    print(f"{count} place(s) cut an address to 32 bits (by type)")
    return 1 if count else 0


def main(filters):
    if "--types" in filters:
        return main_typed([f for f in filters if f != "--types"])
    count = 0
    for path in sorted(glob.glob(os.path.join(ROOT, "**", "*.*"), recursive=True)):
        name = os.path.relpath(path, ROOT).replace("\\", "/")
        if not name.endswith((".cpp", ".h")) or name.startswith("test/") or "_test" in name:
            continue
        if filters and not any(f in name for f in filters):
            continue
        previous = ""
        for number, line in compiled_lines(path):
            code = line.split("//")[0]
            if not code.lstrip().startswith("static_assert") and any(c.search(code) for c in CUTS) and "x64-ok" not in line and "x64-ok" not in previous:
                print(f"{name}:{number}: {line.strip()[:170]}")
                count += 1
            previous = line
    print(f"{count} place(s) cut an address to 32 bits")
    return 1 if count else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
