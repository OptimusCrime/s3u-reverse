"""Places in the 64-bit program's code that cut an address to 32 bits.

    python tools/x64_cuts.py [folder-or-file filter...]

An explicit cast is silent in the compiler (the implicit ones are errors
there, tools/x64_survey.py), so they are searched here: only in the code the
direct build compiles, without tests. A line that is right as it is (a value
that is no address, a file offset, a Windows handle's 32 bits) says why in a
comment with `x64-ok`.
"""
import glob
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "s3re")
OFF = re.compile(r"#\s*if\s+S3RE_WITH_TESTS\b|#\s*ifndef\s+(_WIN64|S3RE_DIRECT_CALLS)\b|#\s*if\s+!\s*defined\(_WIN64\)|#\s*ifdef\s+S3RE_WITH_TESTS\b")
ON = re.compile(r"#\s*ifdef\s+(_WIN64|S3RE_DIRECT_CALLS)\b")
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


def main(filters):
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
