"""Literal object sizes in code the 64-bit program compiles.

    python tools/x64_sizes.py [folder-or-file filter...]

A block allocated with the original's literal size (`GameOperatorNew(0x20)`,
`kMouseBytes = 0x24`) is too small in 64 bits when the object holds a pointer,
and nothing reports it: the constructor writes past the block. Lists the
literal sizes given to an allocation; the rule is `sizeof(Type)`
(docs/64bit_plan.md). A size that does not depend on pointers (text, a packet)
says so in a comment with `x64-ok`.
"""
import glob
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "s3re")
LITERAL = r"(?:0x[0-9a-fA-F]+|\d\d+)"
CONSTANT = re.compile(r"constexpr\s+[\w:]+\s+(k\w+(?:Bytes|Size))\s*=\s*" + LITERAL + r"\s*;(.*)")
# The functions that allocate; their first or second argument is the size.
NEW = r"(?:OperatorNew|\bNew\w*|AllocateObject|ConstructThrownObject|ThrowWithMessage|MakeStatic)(?:<[^;()]*>)?\)?\s*\("
DIRECT = re.compile(r"OperatorNew\)?\s*\(\s*" + LITERAL + r"\b")


def compiled(path):
    """(number, line) of the lines the 64-bit build compiles, comments kept."""
    stack = []
    with open(path, encoding="utf-8", errors="replace") as source:
        for number, line in enumerate(source, 1):
            text = line.strip()
            if re.match(r"#\s*if", text):
                stack.append(not re.match(r"#\s*if\s+(S3RE_WITH_TESTS\b|!S3RE_64BIT\(\))", text))
            elif re.match(r"#\s*else", text) and stack:
                stack[-1] = not stack[-1]
            elif re.match(r"#\s*endif", text) and stack:
                stack.pop()
            elif all(stack):
                yield number, line.rstrip("\n")


def findings(path):
    lines = list(compiled(path))
    text = "\n".join(line.split("//")[0] for _, line in lines)
    for number, line in lines:
        if "x64-ok" in line:
            continue
        constant = CONSTANT.search(line)
        if constant and re.search(NEW + r"[^;{]*?\b" + constant[1] + r"\b", text):
            yield number, line.strip()
        elif DIRECT.search(line.split("//")[0]):
            yield number, line.strip()


def main():
    filters = sys.argv[1:]
    count = 0
    for path in sorted(glob.glob(os.path.join(ROOT, "**", "*.*"), recursive=True)):
        name = os.path.relpath(path, ROOT).replace("\\", "/")
        if not name.endswith((".cpp", ".h")) or "_test" in name or name.startswith("test/"):
            continue
        if filters and not any(f in name for f in filters):
            continue
        for number, line in findings(path):
            print(f"{name}:{number}: {line[:150]}")
            count += 1
    print(f"{count} literal size(s)")


if __name__ == "__main__":
    main()
