#!/usr/bin/env python3
"""How far the code is from ordinary C++ (standalone stage 4): the numbers
behind "Ordinary C++" on docs/progress.html.

Our functions were written against the original's memory, so some of them
still reach it in ways the compiler can't check. Counted, in code that is
part of the game (not tests, tooling, the host or the hook machinery):

  cast     reinterpret_cast: memory read as another type, or an address kept
           in an integer; a call of a file's own helper that only turns a
           pointer into a number (`Address(p)`, `Word(p)`) is one too
  table    virtual calls through a vtable slot picked by number (a real
           virtual function, or a view such as ui/element_virtuals.h, is
           checked by the compiler and not counted)
  untyped  functions whose object is a `void*` or a number
  called   calls with a hand-written function type (S3RE_CALL_AS)

A function is "clean" if it has none of these. The goal is 100 %. Virtual
functions are not a problem in themselves: the goal is real ones.

Documented exceptions (user decision 2026-12-19): a few casts are forced by
the original's memory (the MSVC 6 allocator byte taken from a leftover
register, ...). Each such idiom has exactly one named helper, documented in
docs/reimplementation_notes.md ("Documented exceptions") and listed in
EXCEPTION_HELPERS below; a call of one is counted as "exception", not as a
cast. A function whose only findings are such calls is a "documented
exception": neither clean (ordinary C++) nor unfinished work. The helpers'
own casts count as their exception; a helper defined anywhere else than its
home file is an error.

Not counted as unclean: S3RE_CALL (it names our function, and the compiler
checks the arguments; the address in it goes away with the injected build),
and generated files (compiler stubs, class data), listed apart.

Textual, so approximate: good for the trend and for finding the next place.

Usage:
  python tools/idiomatic.py                  # per area
  python tools/idiomatic.py --files [AREA]   # the files with the most left
  python tools/idiomatic.py --list PATH      # every place in matching files
  python tools/idiomatic.py --history        # per commit, since stage 4
"""

from __future__ import annotations

import argparse
import collections
import hashlib
import json
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = "src/s3re"
CACHE = ROOT / "build" / "idiomatic-cache.json"
HISTORY_START = "2c788177"  # stage 4 starts here; before it the tests were not marked as such

METRICS = {
    "cast": "Unchecked casts",
    "table": "Calls by table slot",
    "untyped": "Functions with an untyped object",
    "called": "Calls with a hand-written type",
}
CAST = re.compile(r"\breinterpret_cast\s*<")
CALLED = re.compile(r"\bS3RE_CALL_AS\s*\(")
# vtable[slot], and (*static_cast<void* const* const*>(object))[0]
TABLE = re.compile(r"\bvtable\b(?:\.get\(\))?\)*\[|\*\s*(?:const\s*)?\*\s*(?:const\s*)?>\([^;\n]*?\)\)\s*\[")
SLOT_PARAMETER = re.compile("(?:" + TABLE.pattern + r")[^\]\n]*\b(?:k?[sS]lot|offset)\b")
UNTYPED = re.compile(r"\((?:const\s+)?(?:void\s*\*(?:\s*const)?|(?:std::)?uint(?:32|ptr)_t)\s*/?\*?\s*"
                     r"(?:self|selfArg|selfAddress|object)\b")
# Address(const void* p) { return ...reinterpret_cast<std::uintptr_t>(p)...; }
TO_NUMBER = re.compile(r"^(?:(?:inline|static|constexpr)\s+)*std::uint(?:32|ptr)_t\s+(\w+)\s*\([^(),]*\*\s*(\w+)\)\s*(?:noexcept\s*)?"
                       r"\{\s*return\s[^;{}]*\breinterpret_cast<std::uint(?:32|ptr)_t>\(\2\)[^;{}]*;\s*\}\s*$")
# helper name -> its home file (relative to the repository)
EXCEPTION_HELPERS = {
    "AllocatorByteFrom": "src/s3re/msvc6/allocator_byte.h",  # MSVC 6 allocator byte from a leftover register
    "ByteOverLeftover": "src/s3re/msvc6/leftover_register.h",  # a byte result in AL over a leftover pointer
    "ProcedureAs": "src/s3re/game/framework/win32_api_idioms.h",  # GetProcAddress's result as its function type
    "AllocatedBufferArgument": "src/s3re/game/framework/win32_api_idioms.h",  # FormatMessage ALLOCATE_BUFFER's char**
    "WindowLongOf": "src/s3re/game/framework/win32_api_idioms.h",  # an object pointer stored as a window long
    "WindowLongObject": "src/s3re/game/framework/win32_api_idioms.h",  # the object pointer read back from a window long
    "UntypedOutArgument": "src/s3re/game/framework/win32_api_idioms.h",  # a typed pointer given to an API's void** out parameter
    "MessagePointer": "src/s3re/game/framework/win32_api_idioms.h",  # a pointer carried in a message's WPARAM/LPARAM
}
EXCEPTION_CALL = re.compile(r"(?<![\w.>])(?:\w+::)*(?:" + "|".join(EXCEPTION_HELPERS) + r")\s*(?:<[^;{}]*?>)?\s*\(")
EXCEPTION_DEFINITION = re.compile(r"^[^;{}()]*\b(" + "|".join(EXCEPTION_HELPERS) + r")\s*\([^;{}]*\)\s*(?:noexcept\s*)?\{",
                                  re.M)
NOT_FUNCTION = re.compile(r"(?:#|namespace\b|struct\b|class\b|enum\b|union\b|extern\s+\"|using\b|typedef\b|\}|\)|S3RE_HOOK)")
NAME = re.compile(r"([\w~:]+)\s*\(")


def without_tests(text: str) -> str:
    """Blank lines in place of `#if S3RE_WITH_TESTS` parts."""
    out, depth, skip = [], 0, None
    for line in text.split("\n"):
        directive = line.strip()
        if directive.startswith("#"):
            word = directive[1:].strip()
            if word.startswith("if"):
                depth += 1
                if skip is None and "S3RE_WITH_TESTS" in word and "!" not in word:
                    skip = depth
            elif word.startswith("endif"):
                if skip == depth:
                    skip = None
                depth -= 1
            elif word.startswith("else") and skip == depth:
                skip = None
        out.append("" if skip is not None else line)
    return "\n".join(out)


def code_only(text: str) -> str:
    """Without comments and the contents of strings; lines are kept."""
    text = re.sub(r"/\*.*?\*/", lambda m: "/**/" + "\n" * m[0].count("\n"), text, flags=re.S)
    text = re.sub(r"//[^\n]*", "", text)
    return re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', text)


def functions(lines):
    """(first line, last line) of every function defined at file level."""
    start = None   # first line of a declaration being read
    i = 0
    while i < len(lines):
        line = lines[i]
        if not line.strip():
            start = None
        elif start is None and not line[0].isspace():
            if line.startswith("template") and line.rstrip().endswith(">"):
                i += 1
                continue
            start = None if NOT_FUNCTION.match(line) else i
        if start is not None:
            header = " ".join(lines[start:i + 1])
            if "{" in header and "(" in header.split("{", 1)[0] and "=" not in header.split("(", 1)[0]:
                end = i
                if header.count("{") != header.count("}"):
                    while end + 1 < len(lines) and not lines[end].startswith("}"):
                        end += 1
                yield start, end
                i, start = end, None
            elif ";" in line or "{" in line:
                start = None
        i += 1


def places(text: str):
    """[(metric, line number)] and the functions' line ranges."""
    code = code_only(without_tests(text))
    lines = code.split("\n")
    ranges = list(functions(lines))
    # Local helpers that call a slot given as a parameter: each call of one
    # is a call by slot.
    helpers = set()
    to_number = {}  # name -> the line of its definition
    headers = []
    for a, b in ranges:
        header = " ".join(lines[a:b + 1]).split("{", 1)[0]
        headers.append(header)
        above = lines[a - 1] if a and lines[a - 1].startswith("template") else ""
        if re.search(r"\b(?:k?[sS]lot|offset)\b", header + above) and SLOT_PARAMETER.search("\n".join(lines[a:b + 1])):
            name = NAME.search(header)
            if name:
                helpers.add(name[1])
        converter = TO_NUMBER.match(" ".join(lines[a:b + 1]).strip()) if b - a < 4 else None
        if converter:
            to_number[converter[1]] = a + 1
    number_call = re.compile(r"(?<![\w.>:])(?:" + "|".join(map(re.escape, sorted(to_number))) + r")\s*\(") if to_number else None
    call = re.compile(r"\b(?:" + "|".join(map(re.escape, sorted(helpers))) + r")\s*(?:<[^;()]*>)?\s*\(") if helpers else None
    # The documented-exception helpers' own definitions: their casts are the exception.
    helper_lines = set()
    for (a, b), header in zip(ranges, headers):
        name = NAME.search(header)
        if name and name[1].split("::")[-1] in EXCEPTION_HELPERS:
            helper_lines.update(range(a + 1, b + 2))
    found = []
    for number, line in enumerate(lines, 1):
        if number in helper_lines:
            found += [("exception", number)] * len(CAST.findall(line))
            continue
        found += [("exception", number)] * len(EXCEPTION_CALL.findall(line))
        for metric, pattern in (("cast", CAST), ("called", CALLED), ("table", TABLE)):
            found += [(metric, number)] * len(pattern.findall(line))
        if number_call and number not in to_number.values():
            found += [("cast", number)] * len(number_call.findall(line))
        if call:
            found += [("table", number)] * len(call.findall(line))
    for (a, _), header in zip(ranges, headers):
        if UNTYPED.search(header):
            found.append(("untyped", a + 1))
    return sorted(found, key=lambda f: f[1]), ranges


def measure_text(text: str) -> dict:
    """functions, clean ones, the counts per metric, "documented" (functions
    whose only findings are documented-exception helpers) and "exception"
    (the helper calls)."""
    found, ranges = places(text)
    counts = collections.Counter(metric for metric, _ in found)
    clean = documented = 0
    for a, b in ranges:
        inside = {metric for metric, number in found if a + 1 <= number <= b + 1}
        if not inside:
            clean += 1
        elif inside == {"exception"}:
            documented += 1
    return {"functions": len(ranges), "clean": clean, **{m: counts[m] for m in METRICS},
            "documented": documented, "exception": counts["exception"]}


def check_exception_helpers(path: str, text: str) -> None:
    """A documented-exception helper may only be defined in its home file."""
    for match in EXCEPTION_DEFINITION.finditer(code_only(text)):
        if EXCEPTION_HELPERS[match[1]] != path:
            raise SystemExit(f"{path}: defines {match[1]}, a documented-exception helper of "
                             f"{EXCEPTION_HELPERS[match[1]]} (tools/idiomatic.py)")


def is_generated(text: str) -> bool:
    return bool(re.search(r"generated by `?(python )?tools/", re.sub(r"\s*\n// ?", " ", text[:1500]), re.I))


def area_of(path: str) -> str | None:
    """The area a source file counts for; None: not game code."""
    rel = path[len(SOURCE) + 1:]
    parts = rel.split("/")
    if parts[0] not in ("game", "msvc6", "watcom", "thirdparty") or not rel.endswith((".cpp", ".h")):
        return None
    if re.search(r"_test(s|_support|_sprites)?\.(cpp|h)$", rel):
        return None
    if parts[0] != "game":
        return parts[0]
    return parts[1] if len(parts) > 2 and parts[1] != "enums" else "shared headers"


def add(total: dict, part: dict) -> None:
    for key, value in part.items():
        total[key] = total.get(key, 0) + value


def tool_key() -> str:
    return hashlib.sha256(pathlib.Path(__file__).read_bytes()).hexdigest()


def load_cache() -> dict:
    try:
        cache = json.loads(CACHE.read_text(encoding="utf-8"))
        if cache.get("key") == tool_key():
            return cache["blobs"]
    except (OSError, ValueError, KeyError):
        pass
    return {}


def save_cache(blobs: dict) -> None:
    try:
        CACHE.parent.mkdir(exist_ok=True)
        CACHE.write_text(json.dumps({"key": tool_key(), "blobs": blobs}), encoding="utf-8")
    except OSError:
        pass


def entry(text: str) -> dict:
    result = measure_text(text)
    result["generated"] = is_generated(text)
    return result


def working_tree(cache: dict) -> dict[str, dict]:
    """path -> measurement of the files as they are on disk."""
    files = {}
    for path in sorted((ROOT / SOURCE).rglob("*")):
        rel = path.relative_to(ROOT).as_posix()
        if path.is_file() and area_of(rel):
            data = path.read_bytes().replace(b"\r\n", b"\n")
            blob = hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest()
            if blob not in cache:
                text = data.decode("utf-8", "replace")
                check_exception_helpers(rel, text)
                cache[blob] = entry(text)
            files[rel] = cache[blob]
    return files


def per_area(files: dict[str, dict]) -> dict[str, dict]:
    areas = {}
    for path, result in files.items():
        area = "generated" if result["generated"] else area_of(path)
        add(areas.setdefault(area, {}), {k: v for k, v in result.items() if k != "generated"})
    return areas


def hand_written(areas: dict[str, dict]) -> dict:
    total = {}
    for area, result in areas.items():
        if area != "generated":
            add(total, result)
    return total


def git(*arguments: str, data: bytes | None = None) -> bytes:
    return subprocess.run(["git", *arguments], cwd=ROOT, input=data, capture_output=True, check=True).stdout


def history(cache: dict) -> list[list]:
    """[date, commit, functions, clean, one count per metric, documented] per commit that
    changed the sources since stage 4 started."""
    log = git("log", "--reverse", "--format=%h %cs", f"{HISTORY_START}^..HEAD", "--", SOURCE).decode().split()
    points = []
    for commit, date in zip(log[::2], log[1::2]):
        blobs = {}
        for line in git("ls-tree", "-r", commit, "--", SOURCE).decode().splitlines():
            meta, path = line.split("\t", 1)
            if area_of(path):
                blobs[path] = meta.split()[2]
        missing = sorted({b for b in blobs.values() if b not in cache})
        if missing:
            out = git("cat-file", "--batch", data="\n".join(missing).encode() + b"\n")
            at = 0
            for blob in missing:
                end = out.index(b"\n", at)
                size = int(out[at:end].split()[2])
                cache[blob] = entry(out[end + 1:end + 1 + size].decode("utf-8", "replace"))
                at = end + 1 + size + 1
        total = hand_written(per_area({p: cache[b] for p, b in blobs.items()}))
        if total:
            points.append([date, commit, total["functions"], total["clean"], *(total[m] for m in METRICS),
                           total.get("documented", 0)])
    return points


def page_data(with_history: bool = True) -> dict:
    """For docs/progress.html (tools/progress.py)."""
    cache = load_cache()
    files = working_tree(cache)
    areas = per_area(files)
    points = history(cache) if with_history else []
    save_cache(cache)
    # [functions, clean, one count per metric, documented exceptions (functions)]
    row = lambda r: [r["functions"], r["clean"], *(r[m] for m in METRICS), r["documented"]]  # noqa: E731
    hand = {a: r for a, r in areas.items() if a != "generated"}
    worst = sorted(((sum(r[m] for m in METRICS), p) for p, r in files.items() if not r["generated"]), reverse=True)
    return {"metrics": list(METRICS.values()),
            "exceptionUses": hand_written(areas).get("exception", 0),
            "total": row(hand_written(areas)),
            "areas": [[a, *row(r)] for a, r in sorted(hand.items(), key=lambda kv: kv[1]["clean"] - kv[1]["functions"])],
            "generated": row(areas["generated"]) if "generated" in areas else None,
            "files": [[p[len(SOURCE) + 1:], n] for n, p in worst[:15]],
            "history": points}


def print_table(rows) -> None:
    print(f"{'':34}{'functions':>10}{'clean':>8}{'':>8}{'doc.exc':>9}" + "".join(f"{m:>9}" for m in METRICS))
    for name, r in rows:
        share = 100 * r["clean"] / r["functions"] if r["functions"] else 100
        print(f"{name:34}{r['functions']:>10}{r['clean']:>8}{share:>7.1f}%{r['documented']:>9}"
              + "".join(f"{r[m]:>9}" for m in METRICS))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--files", nargs="?", const="", metavar="AREA")
    parser.add_argument("--list", metavar="PATH")
    parser.add_argument("--history", action="store_true")
    args = parser.parse_args()
    cache = load_cache()
    if args.history:
        for point in history(cache):
            print(point[0], point[1], f"{100 * point[3] / point[2]:.2f}% clean", *point[2:])
    elif args.list:
        for path in sorted((ROOT / SOURCE).rglob("*")):
            rel = path.relative_to(ROOT).as_posix()
            if path.is_file() and args.list in rel and area_of(rel):
                text = path.read_text(encoding="utf-8")
                lines = text.split("\n")
                for metric, number in places(text)[0]:
                    print(f"{rel}:{number}: {metric}: {lines[number - 1].strip()[:150]}")
    else:
        files = working_tree(cache)
        if args.files is not None:
            chosen = [(p[len(SOURCE) + 1:], r) for p, r in files.items()
                      if not r["generated"] and args.files in ("", area_of(p))]
            chosen.sort(key=lambda f: -sum(f[1][m] for m in METRICS))
            print_table([(p[-33:], r) for p, r in chosen[:40]])
        else:
            areas = per_area(files)
            print_table(sorted(((a, r) for a, r in areas.items() if a != "generated"),
                               key=lambda f: f[1]["clean"] - f[1]["functions"]))
            print_table([("hand-written, all", hand_written(areas)), ("generated files", areas["generated"])])
    save_cache(cache)
    return 0


if __name__ == "__main__":
    sys.exit(main())
