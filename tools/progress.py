#!/usr/bin/env python3
"""Draw the reimplementation progress as a treemap.

Every known function in S3.EXE is one box, sized by its code size in bytes
and coloured by its status in re/functions.csv. Verified functions are split
by their whole-game evidence (re/whole_game_calls.csv, tools/whole_game.py):
seen in a whole-game check, tests only (0 calls in every check), or not
measured yet. Boxes are grouped by category (game, C runtime, Watcom, ...)
and then by class. Functions we have not identified yet are grouped by
address range.

Writes:
  docs/progress-data.js  (not committed: the workflow .github/workflows/pages.yml
                         makes it again after every push) the data for docs/progress.html, a static page that
                         draws the interactive treemap, totals and history
                         in the browser (open it, or publish both files)
                         (also the "Ordinary C++" part: tools/idiomatic.py)
  docs/progress.svg      a static picture for README.md: the summary bars
                         of docs/progress.html above the treemap
  README.md              the roadmap section between the roadmap markers,
                         from docs/roadmap.json (the milestones, edited by
                         hand; also shown on docs/progress.html)

Usage:  python tools/progress.py            (regenerate both files)
        python tools/progress.py --no-history  (skip reading git history)

No dependencies beyond the standard library. Run it whenever the inventory
changes and commit the result together with the batch.
"""

import argparse
import collections
import csv
import datetime
import html
import io
import json
import re
import pathlib
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import cleanup as cleanup_measure  # noqa: E402  (what the clean-up has left)
import idiomatic  # noqa: E402  (how much of our code is ordinary C++)
import inventory  # noqa: E402  (shares the file locations and baseline loader)
import whole_game  # noqa: E402  (whole-game evidence of verified functions)

ROOT = inventory.ROOT
OUT_DIR = ROOT / "docs"

# Where the statically linked C runtime starts (see CLAUDE.md). Unnamed
# functions after it are counted as runtime code, not game code.
CRT_START = 0x61E4EF
BUCKET = 0x10000  # address range per group of unidentified functions

# status -> (label, colour). Order = legend order, worst to best. The three
# verified_* statuses split inventory status "verified" by whole-game evidence.
STATUS_STYLE = {
    "unknown": ("Not looked at", "#c9ccd1"),
    "classified": ("Classified (class/role known)", "#e8a39b"),
    "identified": ("Identified (purpose known)", "#f2c86b"),
    # C runtime the standalone build takes from the platform's C library
    # (inventory status platform, re/crt_dependencies.md): understood, never
    # reimplemented or verified.
    "platform": ("C runtime, provided by the platform library (not reimplemented)", "#7d8590"),
    "reimplemented": ("Reimplemented, not verified", "#a9d18e"),
    "verified_unmeasured": ("Verified by tests, no whole-game check yet", "#a8c8e6"),
    "verified_tests": ("Verified by tests only (never called in a whole-game check)", "#4f8fc0"),
    "verified_game": ("Verified, and identical in a whole-game check", "#3d9a50"),
}
VERIFIED_STATUSES = ("verified_unmeasured", "verified_tests", "verified_game")
EVIDENCE_STATUS = {whole_game.UNMEASURED: "verified_unmeasured",
                   whole_game.TESTS_ONLY: "verified_tests",
                   whole_game.SEEN: "verified_game"}
CATEGORY_LABEL = {
    "game": "Game code (Blue Byte)",
    "unidentified": "Not yet identified (probably game code)",
    "crt": "C runtime",
    "watcom": "Watcom container library",
    "thirdparty": "Third-party libraries (zlib, libpng)",
    "compiler": "Compiler-generated",
    "stl": "C++ standard library",
    "mfc": "MFC",
}


# ---------------------------------------------------------------- data

def function_sizes() -> dict[int, int]:
    """Size of every known function = distance to the next start of anything
    (function or exception funclet). The starts that are not functions
    (re/not_functions.csv) are not counted as functions: their bytes (up to
    the next start, as for a function) are added to their parent's."""
    starts = set(inventory.load_baseline())
    every_start = set(starts)
    with inventory.BASELINE.open(encoding="utf-8") as f:
        for line in f:
            if line.startswith("0x"):
                every_start.add(int(line.split("\t", 1)[0], 16))
    ordered = sorted(every_start)
    following = {a: b for a, b in zip(ordered, ordered[1:])}
    sizes = {a: max(1, following.get(a, a + 16) - a) for a in starts}
    for row in inventory.load_not_functions():
        sizes[int(row["parent"], 16)] += sizes.pop(int(row["address"], 16))
    return sizes


def load_rows(text: str | None = None) -> dict[int, dict[str, str]]:
    if text is None:
        text = inventory.INVENTORY.read_text(encoding="utf-8")
    return {int(r["address"], 16): r for r in csv.DictReader(io.StringIO(text))}


def build_tree(rows, sizes, baseline, evidence):
    """category -> group -> list of (address, name, status, size)."""
    tree = collections.defaultdict(lambda: collections.defaultdict(list))
    for address, size in sizes.items():
        row = rows.get(address)
        if row:
            category, status, name = row["category"], row["status"], row["name"]
            if status == "verified":
                status = EVIDENCE_STATUS[evidence[address]["category"]]
            group = name.rsplit("::", 1)[0] if "::" in name else "(free functions)"
        else:
            kind, name = baseline[address]
            status = "unknown"
            if kind == "library" or address >= CRT_START:
                category, group = "crt", "(unnamed runtime functions)"
            else:
                category = "unidentified"
                start = address // BUCKET * BUCKET
                group = f"0x{start:06x}-0x{start + BUCKET - 1:06x}"
        tree[category][group].append((address, name, status, size))
    return tree


def totals(tree):
    count = collections.Counter()
    size = collections.Counter()
    for groups in tree.values():
        for functions in groups.values():
            for _, _, status, s in functions:
                count[status] += 1
                size[status] += s
    return count, size


def history(sizes, baseline):
    """(date, commit, verified count, verified bytes, understood bytes,
    whole-game seen bytes, whole-game seen count) for every commit that
    changed the inventory or the whole-game calls. Uses today's sizes.
    Before re/whole_game_calls.csv existed, whole-game results come from the
    inventory notes."""
    log = subprocess.run(
        ["git", "log", "--reverse", "--format=%H %cs", "--", "re/functions.csv",
         "re/whole_game_calls.csv"],
        cwd=ROOT, capture_output=True, text=True, check=True).stdout.split()
    # A commit's point only depends on its files and today's sizes: cached in
    # build/ (not committed), keyed by the sizes.
    import hashlib
    key = hashlib.sha256(json.dumps(sorted(sizes.items())).encode()).hexdigest()
    cache_path = ROOT / "build" / "progress-history-cache.json"
    try:
        cache = json.loads(cache_path.read_text(encoding="utf-8"))
        cached = cache["points"] if cache.get("key") == key else {}
    except (OSError, ValueError, KeyError):
        cached = {}
    points = []
    for commit, date in zip(log[::2], log[1::2]):
        if commit in cached:
            if cached[commit] is not None:
                points.append(tuple(cached[commit]))
            continue
        cached[commit] = None
        text = subprocess.run(["git", "show", f"{commit}:re/functions.csv"],
                              cwd=ROOT, capture_output=True, text=True,
                              encoding="utf-8").stdout
        try:
            rows = load_rows(text)
        except (KeyError, csv.Error):
            continue
        verified = [a for a, r in rows.items() if r.get("status") == "verified" and a in sizes]
        understood = [a for a, r in rows.items()
                      if r.get("status") in ("identified", "platform", "reimplemented", "verified")
                      and a in sizes]
        calls = subprocess.run(["git", "show", f"{commit}:re/whole_game_calls.csv"],
                               cwd=ROOT, capture_output=True, text=True, encoding="utf-8")
        if calls.returncode == 0:
            called = {int(r["address"], 16) for r in whole_game.load(calls.stdout)
                      if int(r["calls"]) > 0}
        else:
            called = whole_game.seen_from_notes(rows)
        seen = [a for a in verified if a in called]
        points.append((date, commit[:7], len(verified),
                       sum(sizes[a] for a in verified), sum(sizes[a] for a in understood),
                       sum(sizes[a] for a in seen), len(seen)))
        cached[commit] = points[-1]
    try:
        cache_path.parent.mkdir(exist_ok=True)
        cache_path.write_text(json.dumps({"key": key, "points": cached}), encoding="utf-8")
    except OSError:
        pass
    return points


# ---------------------------------------------------------------- layout

def squarify(values, x, y, w, h):
    """Squarified treemap (Bruls, Huizing, van Wijk). values sorted descending.
    Returns one (x, y, w, h) per value."""
    total = sum(values)
    if total <= 0 or w <= 0 or h <= 0:
        return [(x, y, 0, 0)] * len(values)
    scale = w * h / total
    areas = [v * scale for v in values]
    rects = []
    i = 0
    while i < len(areas):
        short = min(w, h)
        row = [areas[i]]
        i += 1

        def worst(r):
            s = sum(r)
            return max(max(s * s / (short * short * a), short * short * a / (s * s)) for a in r)

        while i < len(areas) and worst(row + [areas[i]]) <= worst(row):
            row.append(areas[i])
            i += 1
        s = sum(row)
        if w >= h:  # lay the row out as a column on the left
            cw = s / h
            cy = y
            for a in row:
                rects.append((x, cy, cw, a / cw))
                cy += a / cw
            x += cw
            w -= cw
        else:  # as a row on top
            rh = s / w
            cx = x
            for a in row:
                rects.append((cx, y, a / rh, rh))
                cx += a / rh
            y += rh
            h -= rh
    return rects


# ---------------------------------------------------------------- drawing

# The summary above the treemap groups the statuses into the same plain
# buckets as the top of docs/progress.html: (label, statuses, colour, text colour).
SUMMARY_BUCKETS = (
    ("Verified, identical in a whole-game check", ("verified_game",), "#3d9a50", "#ffffff"),
    ("Verified by tests only", ("verified_tests", "verified_unmeasured"), "#4f8fc0", "#ffffff"),
    ("Reimplemented, not verified yet", ("reimplemented",), "#a9d18e", "#1e2924"),
    ("Understood, not reimplemented yet", ("identified",), "#f2c86b", "#1e2924"),
    ("Not understood yet", ("classified", "unknown"), "#e8a39b", "#1e2924"),
    ("C runtime, provided by the platform library", ("platform",), "#7d8590", "#ffffff"),
)
GAME_CATEGORIES = ("game", "unidentified")


def svg_summary(tree, width, esc, fmt) -> tuple[list[str], int]:
    """The headline share and one stacked bar per scope (game code, all
    code), each segment labelled with its own share, plus a legend.
    Returns the SVG elements and their height."""
    scopes = []
    for label, categories, skip in (("Game code", GAME_CATEGORIES, ()),
                                    ("All code", tuple(tree), ()),
                                    ("Excl. platform", tuple(tree), ("platform",))):
        size = collections.Counter()
        for category in categories:
            for functions in tree.get(category, {}).values():
                for _, _, status, s in functions:
                    if status not in skip:
                        size[status] += s
        scopes.append((label, size, sum(size.values()) or 1))
    all_size = scopes[1][1]
    buckets = [b for b in SUMMARY_BUCKETS if b[1] not in (("reimplemented",), ("platform",))
               or all_size[b[1][0]]]
    game_label, game_size, game_total = scopes[0]
    verified = sum(game_size[s] for s in VERIFIED_STATUSES)
    out = [f'<text x="24" y="66" font-size="56" font-weight="600" fill="#1e2924">'
           f'{100 * verified / game_total:.1f}%</text>',
           f'<text x="{24 + 190}" y="62" font-size="28" fill="#1e2924">of the game code is reimplemented '
           f'and verified against the original</text>']
    bar_x, bar_w, bar_h, y = 170, width - 170 - 24, 40, 100
    for label, size, total in scopes:
        out.append(f'<text x="24" y="{y + 27}" font-size="20" font-weight="600" fill="#1e2924">{label}</text>')
        x = bar_x
        for name, statuses, colour, text in buckets:
            part = sum(size[s] for s in statuses)
            if not part:
                continue
            w = bar_w * part / total
            share = f"{100 * part / total:.1f}%"
            out.append(f'<rect x="{fmt(x)}" y="{y}" width="{fmt(w)}" height="{bar_h}" fill="{colour}">'
                       f'<title>{esc(name)}: {share}</title></rect>')
            if w > 10 * len(share) + 12:  # room for the label
                out.append(f'<text x="{fmt(x + w / 2)}" y="{y + 27}" font-size="18" font-weight="600" '
                           f'text-anchor="middle" fill="{text}">{share}</text>')
            x += w
        y += bar_h + 14
    x = bar_x
    y += 8
    for name, statuses, colour, _ in buckets:
        if x + 24 + 9.2 * len(name) > width - 24:  # wrap the legend
            x, y = bar_x, y + 28
        out.append(f'<rect x="{fmt(x)}" y="{y}" width="16" height="16" fill="{colour}"/>'
                   f'<text x="{fmt(x + 24)}" y="{y + 14}" font-size="19" fill="#1e2924">{esc(name)}</text>')
        x += 24 + 9.2 * len(name) + 36
    return out, y + 42


def svg_treemap(tree, width=1600, height=1000) -> str:
    esc = lambda s: html.escape(s, quote=True)  # noqa: E731
    fmt = lambda v: f"{v:.1f}".rstrip("0").rstrip(".")  # noqa: E731
    summary, top = svg_summary(tree, width, esc, fmt)
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height + top}" '
           f'width="{width}" height="{height + top}" font-family="Segoe UI, Helvetica, Arial, sans-serif">',
           f'<rect width="{width}" height="{height + top}" fill="#ffffff"/>', *summary,
           f'<g transform="translate(0 {top})">']

    categories = sorted(tree.items(), key=lambda kv: -sum(f[3] for g in kv[1].values() for f in g))
    cat_sizes = [sum(f[3] for g in groups.values() for f in g) for _, groups in categories]
    for (category, groups), (cx, cy, cw, ch) in zip(categories, squarify(cat_sizes, 0, 0, width, height)):
        functions_in_cat = [f for g in groups.values() for f in g]
        cat_size = cat_sizes[categories.index((category, groups))]
        done = sum(f[3] for f in functions_in_cat if f[2] in VERIFIED_STATUSES)
        game = sum(f[3] for f in functions_in_cat if f[2] == "verified_game")
        header = 18 if ch > 40 and cw > 80 else 0
        label = (f"{CATEGORY_LABEL.get(category, category)} — {100 * done / cat_size:.1f}% verified "
                 f"({100 * game / cat_size:.1f}% in a whole game)")
        out.append(f'<g><rect x="{fmt(cx)}" y="{fmt(cy)}" width="{fmt(cw)}" height="{fmt(ch)}" '
                   f'fill="#2b2f36" stroke="#ffffff" stroke-width="2"/>')
        if header:
            out.append(f'<text x="{fmt(cx + 5)}" y="{fmt(cy + 13)}" font-size="12" font-weight="600" '
                       f'fill="#ffffff">{esc(label)}</text>')
        ordered = sorted(groups.items(), key=lambda kv: -sum(f[3] for f in kv[1]))
        group_sizes = [sum(f[3] for f in fs) for _, fs in ordered]
        inner = squarify(group_sizes, cx + 2, cy + header + 1, cw - 4, ch - header - 3)
        for (group, functions), (gx, gy, gw, gh) in zip(ordered, inner):
            gheader = 11 if gh > 30 and gw > 60 else 0
            out.append(f'<g>'
                       f'<rect x="{fmt(gx)}" y="{fmt(gy)}" width="{fmt(gw)}" height="{fmt(gh)}" '
                       f'fill="#5b616b" stroke="#2b2f36" stroke-width="0.6"/>')
            if gheader:
                max_chars = int(gw / 5.2)
                name = group if len(group) <= max_chars else group[:max(1, max_chars - 1)] + "…"
                out.append(f'<text x="{fmt(gx + 2)}" y="{fmt(gy + 8.5)}" font-size="8.5" '
                           f'fill="#ffffff">{esc(name)}</text>')
            functions = sorted(functions, key=lambda f: -f[3])
            leaves = squarify([f[3] for f in functions], gx + 0.5, gy + gheader + 0.5, gw - 1, gh - gheader - 1)
            # One path per look, not one rectangle per function: a fraction of the size.
            # (No tooltips: a picture in a README has none; docs/progress.html does.)
            shapes = {}
            for (_, _, status, _), (lx, ly, lw, lh) in zip(functions, leaves):
                if lw < 0.05 or lh < 0.05:
                    continue
                look = (STATUS_STYLE[status][1], lw > 2 and lh > 2)
                shapes.setdefault(look, []).append(f"M{fmt(lx)} {fmt(ly)}h{fmt(lw)}v{fmt(lh)}h-{fmt(lw)}z")
            for (colour, framed), parts in shapes.items():
                stroke = ' stroke="#ffffff" stroke-width="0.3"' if framed else ""
                out.append(f'<path fill="{colour}"{stroke} d="{"".join(parts)}"/>')
            out.append("</g>")
        out.append("</g>")
    out.append("</g>")
    out.append("</svg>")
    return "\n".join(out)


STATUS_CODE = {s: i for i, s in enumerate(STATUS_STYLE)}


# Bookkeeping prefixes of re/functions.csv notes, dropped from the
# one-line descriptions on the progress page.
NOTE_PREFIXES = (
    re.compile(r"^(Survey|Named) \([^)]*\): "),
    re.compile(r"^Name confirmed \([^)]*\)\. "),
    re.compile(r"^Third-party: "),
    re.compile(r"^Was [^.]*\(renamed in session [^)]*\)\. "),
)
DESCRIPTION_CHARS = 150
# Notes that only say where a function sits or that it exists.
PLACEHOLDER_NOTES = ("Trivial, proven by its bytes", "Virtual function, vtable slot",
                     "inside the code range", "between ", "old iostream library",
                     "stores the vtable of", "Destructor", "Compiler-generated",
                     "After operator delete", "Called only from")


def describe(notes: str) -> str:
    """A one-line description of a function from its inventory note: the
    first sentence without the bookkeeping prefixes, at most
    DESCRIPTION_CHARS characters. Empty for compiler stubs and placeholders."""
    text = notes.strip()
    for _ in range(3):
        for prefix in NOTE_PREFIXES:
            text = prefix.sub("", text)
    # a leading calling-convention note: "(id) thiscall, ret 4: ..."
    text = re.sub(r"^Was \S+( \([^)]*\))?[:.]\s*", "", text)
    text = re.sub(r"^(\([^)]*\)\s*)?(thiscall|cdecl|stdcall|fastcall)?\s*(\([^)]*\))?"
                  r"(,? ?ret [0-9a-fx]+h?)?:\s*", "", text, flags=re.IGNORECASE)
    if (not text or text.lower().startswith(tuple(n.lower() for n in PLACEHOLDER_NOTES))
            or "purpose not yet known" in text[:80]):
        return ""
    depth, end = 0, len(text)
    for i, ch in enumerate(text):
        if ch in "([":
            depth += 1
        elif ch in ")]":
            depth = max(0, depth - 1)
        elif ch in ".;" and depth == 0 and (i + 1 == len(text) or text[i + 1] == " "):
            end = i + (ch == ".")
            break
    text = text[:end].strip()
    first = text.split(" ", 1)[0]
    if first.isalpha() and first.islower():  # a word, not code such as fclose(...)
        text = text[:1].upper() + text[1:]
    if len(text) > DESCRIPTION_CHARS:
        text = text[:DESCRIPTION_CHARS - 1].rsplit(" ", 1)[0] + "…"
    return text


ROADMAP = OUT_DIR / "roadmap.json"
README = ROOT / "README.md"
ROADMAP_BEGIN = "<!-- roadmap:begin (generated by tools/progress.py from docs/roadmap.json; edit that file) -->"
ROADMAP_END = "<!-- roadmap:end -->"
ROADMAP_STATUS = {"done": "done", "current": "in progress", "next": "next", "planned": "planned"}


def load_roadmap() -> dict:
    """docs/roadmap.json: phases of milestones with a status each."""
    roadmap = json.loads(ROADMAP.read_text(encoding="utf-8"))
    for phase in roadmap["phases"]:
        for milestone in phase["milestones"]:
            if milestone["status"] not in ROADMAP_STATUS:
                raise SystemExit(f"{ROADMAP}: unknown status {milestone['status']!r} in {milestone['title']!r}")
    return roadmap


def roadmap_markdown(roadmap: dict) -> str:
    """The README's roadmap section: one numbered table over all phases."""
    lines = [ROADMAP_BEGIN, "",
             f"Where the project stands and what comes next (updated {roadmap['updated']}).", ""]
    number = 0
    for phase in roadmap["phases"]:
        lines += [f"**{phase['title']}**", "", "| # | Milestone | Status | What it means |", "|---|---|---|---|"]
        for milestone in phase["milestones"]:
            number += 1
            status = ROADMAP_STATUS[milestone["status"]]
            if milestone["status"] in ("current", "next"):
                status = f"**{status}**"
            lines.append(f"| {number} | {milestone['title']} | {status} | {milestone['summary']} |")
        lines.append("")
    lines.append(ROADMAP_END)
    return "\n".join(lines)


def update_readme(roadmap: dict) -> None:
    text = README.read_text(encoding="utf-8")
    begin, end = text.find(ROADMAP_BEGIN), text.find(ROADMAP_END)
    if begin < 0 or end < begin:
        raise SystemExit(f"{README}: roadmap markers not found")
    text = text[:begin] + roadmap_markdown(roadmap) + text[end + len(ROADMAP_END):]
    README.write_text(text, encoding="utf-8", newline="\n")


def data_js(tree, points, evidence, rows, roadmap=None, not_functions=0, ordinary=None, x64=None,
            windows=None, cleanup=None) -> str:
    """The data for docs/progress.html, as a script that sets
    window.PROGRESS_DATA (a script file, unlike JSON, also loads from file://).
    "functions": [address, size, status code, group index, name or null,
    one-line description (game, third-party and library code; omitted when
    empty)]. "evidence" has one entry per verified function: [address,
    largest whole-game call count or null if never measured, its set in
    "sourceSets", [seen replacements it may run uncounted inside]]; a set is
    [index in "sourceNames", calls, index, calls...] (most functions share
    theirs with others, and written out they were 45 MB). "notFunctions":
    the number of function-list starts that are not functions
    (re/not_functions.csv, all dead), not counted anywhere else.
    "ordinary": the measure of tools/idiomatic.py (its page_data; its
    "virtual" part: the virtual-classes sub-goal). "x64": docs/x64_progress.json
    (the 64-bit build: files that compile, cut addresses, whole-game checks).
    "windows": docs/windows_progress.json (Windows code left, tools/windows_code.py).
    "cleanup": docs/cleanup_progress.json (the clean-up phase, tools/cleanup.py)."""
    groups, functions = [], []
    for category, category_groups in sorted(tree.items()):
        for group, members in sorted(category_groups.items()):
            groups.append([category, group])
            for address, name, status, size in members:
                entry = [address, size, STATUS_CODE[status], len(groups) - 1,
                         None if status == "unknown" else name]
                row = rows.get(address)
                if row and category != "compiler":
                    description = describe(row["notes"])
                    if description:
                        entry.append(description)
                functions.append(entry)
    functions.sort()
    names = sorted({name for e in evidence.values() for name in e["sources"]})
    index = {name: number for number, name in enumerate(names)}
    sets: dict[tuple, int] = {}
    ev = []
    for address, e in sorted(evidence.items()):
        flat = tuple(value for name, calls in e["sources"].items() for value in (index[name], calls))
        ev.append([address, e["calls"], sets.setdefault(flat, len(sets)), e["via"]])
    data = {"generated": datetime.date.today().isoformat(), "statuses": list(STATUS_STYLE),
            "groups": groups, "functions": functions, "evidence": ev,
            "sourceNames": names, "sourceSets": [list(s) for s in sets],
            "history": [list(p) for p in points], "roadmap": roadmap,
            "notFunctions": not_functions, "ordinary": ordinary, "x64": x64, "windows": windows,
            "cleanup": cleanup}
    body = json.dumps(data, separators=(",", ":"))
    body = body.replace("],[", "],\n[")  # one function per line keeps git diffs readable
    return ("// Generated by tools/progress.py from re/functions.csv. Do not edit.\n"
            f"window.PROGRESS_DATA = {body};\n")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--no-history", action="store_true", help="do not read git history")
    args = parser.parse_args()

    baseline = inventory.load_baseline()
    sizes = function_sizes()
    rows = load_rows()
    evidence = whole_game.classify(rows=rows)
    tree = build_tree(rows, sizes, baseline, evidence)
    treemap = svg_treemap(tree)
    points = [] if args.no_history else history(sizes, baseline)
    roadmap = load_roadmap()
    ordinary = idiomatic.page_data(with_history=not args.no_history)

    x64 = json.loads((OUT_DIR / "x64_progress.json").read_text(encoding="utf-8"))
    x64.pop("_comment", None)
    windows = json.loads((OUT_DIR / "windows_progress.json").read_text(encoding="utf-8"))
    windows.pop("_comment", None)
    cleanup = json.loads((OUT_DIR / "cleanup_progress.json").read_text(encoding="utf-8"))
    cleanup.pop("_comment", None)
    # (the sources as they are now, not as at the last `cleanup.py --record`)
    now, cleanup["folders"], _ = cleanup_measure.measure()
    cleanup["points"] = [p for p in cleanup["points"] if p["date"] != now["date"] or p.get("start")] + [now]

    OUT_DIR.mkdir(exist_ok=True)
    (OUT_DIR / "progress.svg").write_text(treemap, encoding="utf-8", newline="\n")
    not_functions = len(inventory.load_not_functions())
    (OUT_DIR / "progress-data.js").write_text(data_js(tree, points, evidence, rows, roadmap, not_functions,
                                                      ordinary, x64, windows, cleanup), encoding="utf-8", newline="\n")

    count, size = totals(tree)
    total = sum(size.values())
    verified = sum(count[s] for s in VERIFIED_STATUSES)
    verified_size = sum(size[s] for s in VERIFIED_STATUSES)
    print(f"verified {verified} functions, {verified_size:,} of {total:,} bytes "
          f"({100 * verified_size / total:.2f}%)")
    print(f"  identical in a whole-game check: {count['verified_game']} functions "
          f"({size['verified_game']:,} bytes, {100 * size['verified_game'] / total:.2f}%); "
          f"tests only: {count['verified_tests']} "
          f"({sum(1 for e in evidence.values() if e['via'])} of them may run uncounted inside "
          f"our replacements); no whole-game check yet: {count['verified_unmeasured']}")
    rest = total - size["platform"]
    print(f"platform library (C runtime, not reimplemented): {count['platform']} functions, "
          f"{size['platform']:,} bytes; verified excluding it: {verified_size:,} of {rest:,} bytes "
          f"({100 * verified_size / rest:.2f}%)")
    print(f"not functions: {not_functions} rows, all dead inside verified "
          "parents (re/not_functions.csv; excluded from the totals, their bytes count with the parent)")
    functions, clean, *left = ordinary["total"]
    documented = left[len(ordinary["metrics"])]
    print(f"ordinary C++: {clean} of {functions} hand-written functions ({100 * clean / functions:.2f}%); "
          f"documented exceptions: {documented} ({100 * documented / functions:.2f}%, "
          f"{ordinary['exceptionUses']} helper calls); left: "
          + ", ".join(f"{n} {m.lower()}" for m, n in zip(ordinary["metrics"], left)))
    v = ordinary["virtual"]
    print(f"  virtual classes (sub-goal): {v['real']} of {v['real'] + v['remaining']} classes real C++ "
          f"(compiler-made vtable); left: {v['sites']} places naming an original vtable "
          f"({v['stores']} `vtable = ` stores), {v['views']} Virtual() view calls")
    now, runnable = x64["points"][-1], [c for c in x64["checks"] if not c.get("blocked")]
    print(f"64-bit: {now['compile']} of {now['files']} files compile, {now['cuts']} cut addresses; whole-game checks "
          f"identical: {sum(bool(c['low']) for c in runnable)} (low addresses) and "
          f"{sum(bool(c['high']) for c in runnable)} (high) of {len(runnable)}")
    now, parts = windows["points"][-1], windows["parts"]
    print(f"Windows code: {now['files'] - now['filesLeft']} of {now['files']} game code files without a Windows header; "
          f"{now['functions'] - now['functionsLeft']} of {now['functions']} Windows functions no longer called; "
          f"{sum(p['status'] == 'replaced' for p in parts)} of {len(parts)} parts of the system layer replaced")
    now, steps = cleanup["points"][-1], cleanup["steps"]
    print(f"clean-up: {sum(s['status'] == 'done' for s in steps)} of {len(steps)} steps done; "
          f"{sum(now['scaffolding'].values()):,} lines to delete, {sum(now['habits'].values()):,} places to rewrite")
    update_readme(roadmap)
    print(f"wrote {OUT_DIR / 'progress.svg'} and {OUT_DIR / 'progress-data.js'}; README.md roadmap")
    return 0


if __name__ == "__main__":
    sys.exit(main())
