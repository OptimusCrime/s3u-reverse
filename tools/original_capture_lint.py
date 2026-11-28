"""Flags namespace-scope initializers that copy an Original_ pointer.

S3RE_HOOK declares `Original_X = (FnType)address`; hooks::InstallAll (in
DllMain, after the DLL's static initializers) points it at the Detours
trampoline. A namespace-scope table such as

    const Pair kPairs[] = {{Original_X, &X}, ...};

is initialized before that, so it holds the hooked address: calling it runs
ours, and a test comparing "original" against ours compares ours with ours
(found by wip/small-r9, 2026-11-28: 18 tables in msvc6/, watcom/ and
thirdparty/; WatcomSortedFind_MatchOriginal was one). Take the address
(`&Original_X`, read when the test runs) or build the table in a function.

Part of `inventory.py check`; `python tools/original_capture_lint.py` lists
the findings.
"""

from __future__ import annotations

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "s3re")

# A declaration at column 0 with an initializer: `T name[] = {`, `T name{`,
# `T name = {`, `T name = Original_...;` (not a function: no `(` before
# the initializer).
DECLARATION = re.compile(r"^(?:static |const |constexpr |inline )*[A-Za-z_][\w:<>, *&]*\s+(\w+)\s*(?:\[[^\]]*\])?\s*(=|\{)")
COPY = re.compile(r"(?<![&\w])Original_\w+")
NOT_DECLARATIONS = ("namespace", "struct", "class", "enum", "union", "using", "template", "extern", "typedef", "#")


def strip_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)


def initializer_end(text: str, start: int) -> int:
    """The index after the `;` that ends the statement starting at `start`
    (braces and parentheses balanced)."""
    depth = 0
    for i in range(start, len(text)):
        c = text[i]
        if c in "{(":
            depth += 1
        elif c in "})":
            depth -= 1
        elif c == ";" and depth == 0:
            return i + 1
    return len(text)


def findings() -> list[str]:
    out = []
    for folder, _, files in os.walk(SRC):
        for name in sorted(files):
            if not name.endswith(".cpp"):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding="utf-8", errors="replace") as f:
                text = strip_comments(f.read())
            offset = 0
            depth = 0  # brace depth outside namespaces is tracked coarsely below
            for line in text.split("\n"):
                line_start = offset
                offset += len(line) + 1
                if not line or line[0] in " \t}" or line.startswith(NOT_DECLARATIONS):
                    continue
                m = DECLARATION.match(line)
                if m is None or "(" in line[: m.start(2)]:
                    continue
                end = initializer_end(text, line_start + m.start(2))
                body = text[line_start:end]
                if COPY.search(body):
                    number = text.count("\n", 0, line_start) + 1
                    rel = os.path.relpath(path, ROOT).replace(os.sep, "/")
                    out.append(f"{rel}:{number}: namespace-scope {m.group(1)} copies an Original_ pointer before the "
                               "hooks are installed (use &Original_X or a function-local table)")
    return out


if __name__ == "__main__":
    found = findings()
    for line in found:
        print(line)
    print(f"{len(found)} finding(s)")
    sys.exit(1 if found else 0)
