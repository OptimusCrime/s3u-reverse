#!/usr/bin/env python3
"""Pointer arithmetic with 32-bit unsigned values that may stand for negative
numbers: right in 32 bits (the sum wraps), 4 GB off in 64 bits. Found in the
syntax tree by Visual Studio's clang-query.

Usage: python tools/x64_offsets.py [filter] [--jobs N]
"""
import argparse
import concurrent.futures
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import x64_survey  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CLANG = (r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\Llvm\x64\bin\clang-query.exe")
SRC = x64_survey.SOURCES
# An unsigned 32-bit expression that can be a wrapped negative number: a
# difference, or a signed value cast to unsigned.
QUERY = r"""
let u32 hasType(hasCanonicalType(anyOf(asString("unsigned int"), asString("const unsigned int"))))
let signedCast explicitCastExpr(u32, hasSourceExpression(ignoringParenImpCasts(expr(hasType(hasCanonicalType(anyOf(asString("int"), asString("short"), asString("long"), asString("const int"), asString("const short"), asString("const long")))), unless(integerLiteral())))), unless(isInTemplateInstantiation()))
let minus binaryOperator(hasOperatorName("-"), u32, unless(hasRHS(ignoringParenImpCasts(integerLiteral(equals(1))))))
let negate unaryOperator(hasOperatorName("-"), u32)
let source expr(anyOf(signedCast, minus, negate))
let variable declRefExpr(to(varDecl(hasInitializer(anyOf(ignoringParenImpCasts(source), hasDescendant(source))))))
let offset expr(u32, anyOf(source, hasDescendant(source), variable, hasDescendant(variable)))
set output diag
set bind-root true
match binaryOperator(hasAnyOperatorName("+", "-", "+=", "-="), hasType(hasCanonicalType(pointerType())), hasRHS(ignoringParenImpCasts(offset)))
match binaryOperator(hasOperatorName("+"), hasType(hasCanonicalType(pointerType())), hasLHS(ignoringParenImpCasts(offset)))
match arraySubscriptExpr(hasIndex(ignoringParenImpCasts(offset)))
"""

EXAMPLE = """typedef unsigned int U;
unsigned short* A(unsigned short* p, int x) { return p + static_cast<U>(x); }  // found
unsigned short* B(unsigned short* p, U a, U b) { return p + (a - b); }  // found
unsigned short C(unsigned short* p, int x) { const U o = static_cast<U>(x - 3); return p[o]; }  // found
unsigned char* D(unsigned char* p, int row) { return p + static_cast<U>(row) * 8; }  // found
void E(unsigned char** p, int r) { *p += static_cast<U>(r) >> 1; }  // found
unsigned short* F(unsigned short* p, U a) { return p + a; }
unsigned short G(unsigned short* p, U a) { return p[a - 1]; }
"""


def run(path, query, env):
    flags = [f for f in x64_survey.FLAGS if not re.match(r"[/-](Zs|MP|c$|analyze)", f)]
    command = [CLANG, "-f", query, path, "--", "clang-cl", "--driver-mode=cl", "-m64", "/w",
               "-Wno-everything", "-ferror-limit=0", *flags, f"/I{SRC}", f"/I{os.path.dirname(SRC)}",
               *(f"/I{ROOT}/build/x86-direct/_deps/{d}" for d in ("detours-src/src", "stb-src"))]
    result = subprocess.run(command, env=env, capture_output=True, text=True, errors="replace")
    found = set(re.findall(r"^(\S.*?)\((\d+),\d+\): note: \"root\" binds here", result.stdout, re.M))
    errors = len(re.findall(r"(?:fatal )?error:", result.stderr))
    return found, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("filter", nargs="?", default="")
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--self-test", action="store_true", help="the search finds the known cases in EXAMPLE")
    parser.add_argument("--verbose", action="store_true")
    options = parser.parse_args()
    query = os.path.join(ROOT, "build", "x64_offsets.query")
    with open(query, "w", encoding="utf-8") as f:
        f.write("\n".join(line for line in QUERY.splitlines() if line.strip()) + "\n")
    env = x64_survey.environment()
    if options.self_test:
        path = os.path.join(ROOT, "build", "x64_offsets_example.cpp")
        with open(path, "w", encoding="utf-8") as f:
            f.write(EXAMPLE)
        lines = sorted(int(line) for _, line in run(path, query, env)[0])
        wanted = [k for k, line in enumerate(EXAMPLE.splitlines(), 1) if "// found" in line]
        print("self-test:", "OK" if lines == wanted else f"found lines {lines}, expected {wanted}")
        return lines != wanted
    files = [os.path.join(SRC, f) for f in x64_survey.direct_sources() if options.filter in f.replace("\\", "/")]
    found, broken = set(), []
    with concurrent.futures.ThreadPoolExecutor(options.jobs) as pool:
        for path, (places, errors) in zip(files, pool.map(lambda p: run(p, query, env), files)):
            # (only our own files, not Windows' headers)
            found |= {(os.path.normpath(a), int(b)) for a, b in places
                      if os.path.normcase(os.path.normpath(a)).startswith(os.path.normcase(SRC))}
            if errors:
                broken.append((path, errors))
    for path, line in sorted(found):
        with open(path, encoding="utf-8") as f:
            text = f.read().split("\n")[line - 1].strip()
        if "x64-ok" not in text:
            print(f"{os.path.relpath(path, SRC)}:{line}: {text[:150]}")
    print(f"{len(files)} files, {len(found)} places; {len(broken)} files clang could not read completely")
    if options.verbose:
        for path, errors in broken:
            print(" ", path, errors)


if __name__ == "__main__":
    sys.exit(main())
