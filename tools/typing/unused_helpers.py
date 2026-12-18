"""Helpers with casts that the game code no longer calls.

A file-level function (written at column 0, not a hooked or exported
function: no __fastcall/__stdcall/__cdecl, no S3RE_ macro in its head) that
contains a reinterpret_cast and whose name appears nowhere else in the
game code of the whole tree (outside `#if S3RE_WITH_TESTS` and outside test
files, the same split as tools/idiomatic.py):
  - not in test code either: dead, deleted with the comment above it;
  - only in test code: put under `#if S3RE_WITH_TESTS` where it is.
Names are matched as words over the whole tree, so a name that is also
something else's keeps its helper (only ever errs on keeping). Repeats until
nothing changes, since a deleted helper can leave others unused.
The build decides: a helper that was still needed fails to compile.

  python tools/typing/unused_helpers.py [--write] [PATH...]   (default: src/s3re)
"""
from __future__ import annotations

import os
import re
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import idiomatic  # noqa: E402

SOURCE = idiomatic.SOURCE  # relative to ROOT, like idiomatic.area_of wants
HEAD = re.compile(r"^(?:template <[^\n]*>\n)?(?!(?:return|else|if|for|while|switch|case|do|namespace|struct|class|enum|union|using|typedef|S3RE_)\b)"
                  r"[A-Za-z_][\w:<>,\*& ]*?\b(\w+)\(([^;{}]|\n)*?\)\s*(?:const\s*)?(?:noexcept\s*)?\{", re.M)
EXPORTED = re.compile(r"__fastcall|__stdcall|__cdecl|S3RE_|extern\s+\"C\"|\boperator\b")
WORD = re.compile(r"\b\w+\b")


def blank_code(text):
    """Comments and string contents as spaces; every offset and line stays."""
    keep = lambda m: re.sub(r"[^\n]", " ", m[0])
    text = re.sub(r"/\*.*?\*/|//[^\n]*", keep, text, flags=re.S)
    return re.sub(r'"(?:[^"\\\n]|\\.)*"', lambda m: '"' + " " * (len(m[0]) - 2) + '"', text)


def sources(paths):
    for top in paths:
        for folder, _, names in os.walk(top):
            for name in names:
                path = os.path.join(folder, name).replace("\\", "/")
                if idiomatic.area_of(path) is not None or re.search(r"_test(s|_support|_sprites)?\.(cpp|h)$", path):
                    yield path


def is_test_file(path):
    return bool(re.search(r"_test(s|_support|_sprites)?\.(cpp|h)$", path))


def body_end(text, start):
    depth, i = 1, start
    while depth and i < len(text):
        depth += text[i] == "{"
        depth -= text[i] == "}"
        i += 1
    return i


def test_ranges(text):
    """Character ranges of the `#if S3RE_WITH_TESTS` parts."""
    blank = idiomatic.without_tests(text)
    ranges, offset, start = [], 0, None
    for original, kept in zip(text.split("\n"), blank.split("\n")):
        inside = original != kept or (start is not None and not kept)
        if inside and start is None:
            start = offset
        elif not inside and start is not None:
            ranges.append((start, offset))
            start = None
        offset += len(original) + 1
    if start is not None:
        ranges.append((start, len(text)))
    return ranges


def anonymous_ranges(code):
    """Character ranges of the anonymous namespaces (`namespace {`)."""
    ranges = []
    for match in re.finditer(r"\bnamespace\s*\{", code):
        ranges.append((match.end(), body_end(code, match.end())))
    return ranges


def candidates(path, text):
    """[(name, start, end, local)] of the file-level functions with casts in its game code
    (local: in an anonymous namespace or static)."""
    code = blank_code(text)
    tests = test_ranges(text)
    anonymous = anonymous_ranges(code)
    found = []
    for match in HEAD.finditer(code):
        if any(a <= match.start() < b for a, b in tests):
            continue
        head = code[match.start():match.end()]
        end = body_end(code, match.end())
        if EXPORTED.search(head) or "<generated" in code[max(0, match.start() - 2000):match.start()].split("</generated")[-1]:
            continue
        if not idiomatic.CAST.search(code[match.start():end]):
            continue
        local = any(a <= match.start() < b for a, b in anonymous) or re.match(r"(?:template <[^\n]*>\n)?static\b", head)
        found.append((match[1], match.start(), end, bool(local)))
    return found


def counts(files):
    """{path: (game uses, test uses)} of every word in each file."""
    result = {}
    for path, text in files.items():
        code = blank_code(text)
        production = idiomatic.without_tests(code)
        if is_test_file(path):
            result[path] = (Counter(), Counter(WORD.findall(code)))
            continue
        rest = "\n".join(o for o, k in zip(code.split("\n"), production.split("\n")) if o != k)
        result[path] = (Counter(WORD.findall(production)), Counter(WORD.findall(rest)))
    return result


def includers(files):
    """{header: the files that include it, directly or not, and itself}."""
    direct = {}
    for path, text in files.items():
        for name in re.findall(r'^\s*#\s*include\s+"([^"]+)"', text, re.M):
            for header in (f"src/s3re/{name}", os.path.normpath(os.path.join(os.path.dirname(path), name)).replace("\\", "/")):
                if header in files:
                    direct.setdefault(header, set()).add(path)
    result = {}
    for header in files:
        seen, todo = {header}, [header]
        while todo:
            for user in direct.get(todo.pop(), ()):
                if user not in seen:
                    seen.add(user)
                    todo.append(user)
        result[header] = seen
    return result


def with_comment(text, start, end):
    """The span of a function with the comment lines right above it and its line break."""
    while True:
        previous = text.rfind("\n", 0, start - 1) + 1
        if start > 0 and text[previous:start].lstrip().startswith("//"):
            start = previous
        else:
            break
    if text[end:end + 1] == "\n":
        end += 1
    return start, end


def main():
    write = "--write" in sys.argv
    os.chdir(ROOT)
    paths = [p for p in sys.argv[1:] if not p.startswith("--")] or [SOURCE]
    files = {}
    for path in sources(paths if paths != [SOURCE] else [SOURCE]):
        with open(path, encoding="utf-8", newline="") as f:
            files[path] = f.read()
    # Uses are counted in every source file (tooling and host code too).
    for folder, _, names in os.walk("src"):
        for name in names:
            path = os.path.join(folder, name).replace("\\", "/")
            if path.endswith((".cpp", ".h")) and path not in files:
                with open(path, encoding="utf-8", newline="") as f:
                    files[path] = f.read()
    targets = [p for p in sources(paths)]
    deleted, wrapped, casts_deleted, casts_wrapped = [], [], 0, 0
    while True:
        found = {p: candidates(p, files[p]) for p in targets if not is_test_file(p)}
        uses = counts(files)
        users = includers(files)
        changes = {}
        for path, items in found.items():
            names = Counter(item[0] for item in items)
            for name, a, b, local in items:
                # (its own definition and the calls in it are not uses)
                own = len(re.findall(rf"\b{name}\b", blank_code(files[path])[a:b]))
                # A header's helper is used in the files that include it, a .cpp
                # file's local helper in that file, any other in every file.
                where = users[path] if path.endswith(".h") else {path} if local else uses.keys()
                game = sum(uses[w][0][name] for w in where)
                test = sum(uses[w][1][name] for w in where)
                if names[name] > 1 or game - own > 0:
                    continue
                n = len(idiomatic.CAST.findall(blank_code(files[path])[a:b]))
                changes.setdefault(path, []).append((name, a, b, test > 0, n))
        if not changes:
            break
        for path, items in changes.items():
            text = files[path]
            for name, a, b, used_by_tests, n in sorted(items, key=lambda x: -x[1]):
                a, b = with_comment(text, a, b)
                if used_by_tests:
                    text = text[:a] + "#if S3RE_WITH_TESTS\n" + text[a:b] + "#endif  // S3RE_WITH_TESTS\n" + text[b:]
                    wrapped.append(f"{path[len(SOURCE) + 1:]}: {name}")
                    casts_wrapped += n
                else:
                    text = text[:a] + text[b:]
                    deleted.append(f"{path[len(SOURCE) + 1:]}: {name}")
                    casts_deleted += n
            files[path] = text
    for line in deleted:
        print("deleted", line)
    for line in wrapped:
        print("test-only", line)
    print(f"{len(deleted)} deleted ({casts_deleted} casts), {len(wrapped)} put under S3RE_WITH_TESTS ({casts_wrapped} casts)")
    if write:
        for path in targets:
            with open(path, encoding="utf-8", newline="") as f:
                if f.read() == files[path]:
                    continue
            with open(path, "w", encoding="utf-8", newline="") as f:
                f.write(files[path])


if __name__ == "__main__":
    main()
