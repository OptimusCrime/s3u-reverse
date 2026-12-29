#!/usr/bin/env python3
"""Function inventory: validation, progress statistics and name export.

The inventory (re/functions.csv) is the project's record of what each function
in S3.EXE is and how far its reimplementation has come. Ghidra annotations
made through REA are lost when a session closes; this file is the permanent
copy and the source of truth.

Commands:
  check   Validate the inventory against the Ghidra baseline and the source
          code (hooks and tests), and re/whole_game_calls.csv against the
          inventory. Exit code 1 on any error.
  stats   Show progress, with verified functions split by whole-game
          evidence (tools/whole_game.py).
  names   Print a JSON list of {"address", "name"} for re-applying names to a
          fresh REA/Ghidra session (set_addresses_names); includes the
          names of re/not_functions.csv.

Columns of re/functions.csv:
  address      0x-prefixed, 8 lowercase hex digits; rows sorted by address.
  name         Our name, e.g. WinMain or std::string::_Eos (Class::Method).
  category     game | crt | stl | mfc | watcom | thirdparty | compiler
                 game     = written by Blue Byte
                 crt      = Microsoft C runtime (statically linked), including
                            the old iostream library
                 stl      = Microsoft C++ standard library template code
                 mfc      = Microsoft Foundation Classes
                 watcom   = Watcom C++ container library (WC* classes)
                 thirdparty = other statically linked libraries (PaintLib,
                            libpng 1.0.2, zlib 1.1.3, Bruce Dawson's
                            ExceptionHandler.cpp)
                 compiler = other compiler-generated code (e.g. thunks)
  status       classified    = we know which class it belongs to and its role
                               there (vtable slot, destructor), not yet what
                               it does
               identified    = we know what it does and named it accordingly
               reimplemented = our replacement exists (S3RE_HOOK_UNVERIFIED) but
                               there is no verification evidence yet
               verified      = differential tests prove it matches the original
               platform      = category crt only: an MSVC 6 C runtime function
                               the game's behaviour does not depend on; the
                               standalone build uses the platform's C library
                               instead (re/crt_dependencies.md). Counts as
                               understood, never as reimplemented or
                               verified; hook none, no verified_by.
  hook         none | passthrough (logs, then calls the original)
                    | replaced (S3RE_HOOK: our reimplementation runs instead;
                      requires status verified)
                    | unverified (S3RE_HOOK_UNVERIFIED: only installed with
                      `s3re_launcher --unverified`; requires status
                      reimplemented)
  verified_by  Space-separated S3RE_TEST names. Required when verified;
               optional (partial evidence) when reimplemented.
  source_file  Generated, never edited by hand: the original source file the
               function lies in, from the code ranges of re/source_files.csv
               (python tools/source_files.py apply, rerun after `scan`).
                 Volker/GodlyEvents.cpp   inside that file's range
                 unnamed: A.cpp..B.cpp    between the ranges of two named
                                          files (start/end at the edges)
                 (empty)                  library code (category crt, stl,
                                          mfc, watcom, thirdparty, compiler) or the CRT
                                          (from 0x61e4ef)
               The ranges are estimates (re/source_files.md, "Limits"): a
               range runs from the first to the last function that voted
               for the file, so the real file can be larger, unnamed files
               can sit inside a range, and ranges of one or two functions
               are weak evidence. `check` verifies the column is in sync.
  notes        Free text.

Starts in the function lists that are not functions (code inside another
function: catch continuations, tails, epilogues, false starts, the ProtectCD
check's junk targets) have no row here: they are in re/not_functions.csv
(tools/not_functions.py), each with its verified parent and the evidence
that it is dead. `check` validates that file too, requires every known
function start to be in exactly one of the two files, and `stats` and
tools/progress.py leave the not-functions out of the totals.
"""

import collections
import csv
import json
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
INVENTORY = ROOT / "re" / "functions.csv"
BASELINE = ROOT / "re" / "ghidra_functions.tsv"
EXTRA_FUNCTIONS = ROOT / "re" / "extra_functions.tsv"
SOURCE_DIR = ROOT / "src"

COLUMNS = ["address", "name", "category", "status", "hook", "verified_by", "source_file",
           "notes"]
CATEGORIES = ("game", "crt", "stl", "mfc", "watcom", "thirdparty", "compiler")
STATUSES = ("classified", "identified", "platform", "reimplemented", "verified")
HOOKS = ("none", "passthrough", "replaced", "unverified")

ADDRESS_RE = re.compile(r"0x[0-9a-f]{8}")
NAME_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*(::~?[A-Za-z_][A-Za-z0-9_]*)*")
HOOK_RE = re.compile(r"S3RE_(HOOK|HOOK_ALWAYS|HOOK_NAKED|HOOK_UNVERIFIED|HOOK_UNVERIFIED_ALWAYS|PASSTHROUGH)\(\s*(0x[0-9a-fA-F]+)\s*,\s*(\w+)")


def load_baseline() -> dict[int, tuple[str, str]]:
    """All known function starts: Ghidra's list plus the starts the RTTI proves
    that Ghidra missed (kind "rtti"). Funclets are excluded."""
    functions = {}
    with BASELINE.open(encoding="utf-8") as f:
        lines = (line for line in f if not line.startswith("#"))
        for row in csv.DictReader(lines, delimiter="\t"):
            if row["kind"] != "funclet":
                functions[int(row["address"], 16)] = (row["kind"], row["ghidra_name"])
    if EXTRA_FUNCTIONS.exists():
        with EXTRA_FUNCTIONS.open(encoding="utf-8") as f:
            lines = (line for line in f if not line.startswith("#"))
            for row in csv.DictReader(lines, delimiter="\t"):
                address = int(row["address"], 16)
                functions.setdefault(address, (row["kind"], f"sub_{address:08x}"))
    return functions


def load_not_functions() -> list[dict[str, str]]:
    """The rows of re/not_functions.csv (starts that are not functions)."""
    import not_functions
    return not_functions.load_not_functions()


def counted_baseline() -> dict[int, tuple[str, str]]:
    """load_baseline() without the starts that are not functions: the
    functions the progress figures count."""
    excluded = {int(row["address"], 16) for row in load_not_functions()}
    return {a: v for a, v in load_baseline().items() if a not in excluded}


def load_inventory() -> tuple[list[str], list[dict[str, str]]]:
    with INVENTORY.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f)
        return list(reader.fieldnames or []), list(reader)


# Parts of the 1998 compiler's dynamic_cast, which only the 32-bit programs had (the compiler's own is used now).
ONLY_32_BIT = {0x61fb53, 0x61fb6d, 0x61fbc7, 0x61fcc0, 0x61fdf8}


def dropped_functions() -> set[int]:
    """Verified functions deleted since, as nothing needs them (re/dropped_functions.txt)."""
    lines = (ROOT / "re" / "dropped_functions.txt").read_text(encoding="utf-8").splitlines()
    return {int(line.split()[0], 16) for line in lines if line and not line.startswith("#")}


def scan_sources() -> dict[int, tuple[str, str]]:
    """Returns {address: (hook kind, file)}. (The tests verified_by names are in the history: docs/cleanup_plan.md, step 5.)"""
    hooks: dict[int, tuple[str, str]] = {}
    for path in sorted(SOURCE_DIR.rglob("*.cpp")):
        text = path.read_text(encoding="utf-8")
        rel = path.relative_to(ROOT).as_posix()
        for kind, address, _name in HOOK_RE.findall(text):
            kind = {"PASSTHROUGH": "passthrough", "HOOK_UNVERIFIED": "unverified",
                    "HOOK_UNVERIFIED_ALWAYS": "unverified"}.get(
                kind, "replaced")
            hooks[int(address, 16)] = (kind, rel)
    return hooks


def inventory_rows_addresses(rows) -> list[int]:
    return [int(row["address"], 16) for row in rows
            if ADDRESS_RE.fullmatch(row.get("address") or "")]


def check() -> int:
    errors: list[str] = []
    baseline = load_baseline()
    columns, rows = load_inventory()
    code_hooks = scan_sources()

    if columns != COLUMNS:
        errors.append(f"header must be {','.join(COLUMNS)}")
        rows = []

    seen_names: dict[str, str] = {}
    previous = -1
    inventory_hooks: dict[int, str] = {}
    dropped = dropped_functions()
    for line, row in enumerate(rows, start=2):
        where = f"functions.csv:{line}"
        # A row with too many fields (DictReader puts the rest under None)
        # or too few (None values) breaks the tools that rewrite the file
        # (source_files.py apply, round 16).
        if None in row or any(value is None for value in row.values()):
            fields = len(row.get(None) or []) + sum(1 for k, v in row.items() if k is not None and v is not None)
            errors.append(f"{where}: {fields} fields, the header has {len(COLUMNS)}")
            continue
        address_text = row["address"]
        if not ADDRESS_RE.fullmatch(address_text):
            errors.append(f"{where}: address '{address_text}' must look like 0x0045a120")
            continue
        address = int(address_text, 16)
        if address <= previous:
            errors.append(f"{where}: rows must be sorted by address with no duplicates")
        previous = address
        if address not in baseline:
            errors.append(f"{where}: {address_text} is not a known function start "
                          "(re/ghidra_functions.tsv or re/extra_functions.tsv)")

        name = row["name"]
        if not NAME_RE.fullmatch(name):
            errors.append(f"{where}: invalid name '{name}'")
        elif name in seen_names:
            errors.append(f"{where}: name '{name}' also used at {seen_names[name]}")
        seen_names[name] = address_text

        for column, allowed in (("category", CATEGORIES), ("status", STATUSES),
                                ("hook", HOOKS)):
            if row[column] not in allowed:
                errors.append(f"{where}: {column} '{row[column]}' must be one of "
                              f"{', '.join(allowed)}")

        required_hook = {"verified": "replaced", "reimplemented": "unverified"}.get(row["status"])
        if required_hook and row["hook"] != required_hook:
            errors.append(f"{where}: status '{row['status']}' requires hook '{required_hook}'")
        required_status = {"replaced": "verified", "unverified": "reimplemented"}.get(row["hook"])
        if required_status and row["status"] != required_status:
            errors.append(f"{where}: hook '{row['hook']}' requires status '{required_status}'")

        tests = row["verified_by"].split()
        if row["status"] == "platform":
            if row["category"] != "crt":
                errors.append(f"{where}: status 'platform' is only for category 'crt'")
            if row["hook"] != "none" or tests:
                errors.append(f"{where}: status 'platform' requires hook 'none' and no verified_by")
        if row["status"] == "verified" and not tests:
            errors.append(f"{where}: status 'verified' requires verified_by test names")

        if row["hook"] != "none":
            inventory_hooks[address] = row["hook"]
            code = code_hooks.get(address)
            if code is None and (address in ONLY_32_BIT or address in dropped):
                continue
            if code is None:
                errors.append(f"{where}: hook '{row['hook']}' but no S3RE_HOOK/"
                              f"S3RE_PASSTHROUGH for {address_text} in src/")
            elif code[0] != row["hook"]:
                errors.append(f"{where}: hook is '{row['hook']}' but {code[1]} installs "
                              f"a '{code[0]}' hook")

    for address, (kind, path) in sorted(code_hooks.items()):
        if address not in inventory_hooks:
            errors.append(f"{path}: {kind} hook at 0x{address:08x} has no inventory row "
                          "with a matching hook column")

    # The starts that are not functions (re/not_functions.csv): dead code
    # inside verified parents; every known start is accounted for by exactly
    # one of the two files.
    import not_functions
    errors.extend(not_functions.check_errors(rows, baseline))
    accounted = set(inventory_rows_addresses(rows)) | {
        int(row["address"], 16) for row in load_not_functions()
        if ADDRESS_RE.fullmatch(row.get("address") or "")}
    missing = sorted(a for a in baseline if a not in accounted)
    for address in missing[:20]:
        errors.append(f"0x{address:08x}: known function start with no row in functions.csv "
                      "or not_functions.csv")
    if len(missing) > 20:
        errors.append(f"... {len(missing) - 20} more known starts without a row")

    import whole_game  # here: progress.py imports this module the other way round
    errors.extend(whole_game.check_errors())

    import source_files  # the generated source_file column
    errors.extend(source_files.check_errors())

    import typed_access_lint  # no raw world offsets in src/ (CLAUDE.md)
    errors.extend(typed_access_lint.findings())

    import style_lint  # enum narrowing casts, numbers compared with categories (docs/coding_style.md "Checks")
    errors.extend(style_lint.enforced_findings())

    import windows_names  # no Windows names in the finished folders (docs/windows_free_plan.md)
    errors.extend(windows_names.findings(windows_names.survey()))

    import call_lint  # S3RE_CALL names the function registered at its address (game/call.h)
    errors.extend(call_lint.findings())

    import code_addresses  # the declarations behind S3RE_CODE (game/code_addresses.h)
    if not code_addresses.up_to_date():
        errors.append("src/s3re/game/code_addresses.h is out of date: python tools/code_addresses.py gen")

    import class_data  # msvc6/class_data.cpp from game/vtables.h
    if not class_data.up_to_date():
        errors.append("src/s3re/msvc6/class_data.cpp is out of date: python tools/class_data.py gen")
    import class_methods  # the classes' methods (game/world_methods.h, ...) from the replacements
    errors.extend(class_methods.errors())
    import game_texts  # game/texts.h against S3.EXE
    errors.extend(game_texts.findings())
    import game_variables  # the direct build's variables (S3RE_GLOBAL, game/global_access.h)
    if not game_variables.up_to_date():
        errors.append("src/s3re/host/game_variables.cpp is out of date: python tools/game_variables.py gen")

    for error in errors:
        print(f"error: {error}")
    print(f"inventory check: {len(rows)} rows, {len(load_not_functions())} not-functions, "
          f"{len(code_hooks)} hooks, "
          f"{len(errors)} error(s)")
    return 1 if errors else 0


def stats() -> int:
    baseline = counted_baseline()
    not_functions = load_not_functions()
    _, rows = load_inventory()

    kinds = collections.Counter(kind for kind, _ in baseline.values())
    total = len(baseline)
    print(f"Known functions in S3.EXE (excluding exception funclets): {total}")
    print(f"  found by Ghidra: {total - kinds['rtti']} (library matches {kinds['library']}, "
          f"thunks {kinds['thunk']})")
    print(f"  missed by Ghidra, proven by RTTI: {kinds['rtti']}")
    print(f"  (not counted: {len(not_functions)} starts that are not functions, all dead "
          "inside verified parents, re/not_functions.csv)")
    print()

    by_category = collections.defaultdict(collections.Counter)
    for row in rows:
        by_category[row["category"]][row["status"]] += 1
    print(f"Inventory: {len(rows)} functions recorded")
    for category in CATEGORIES:
        counts = by_category.get(category)
        if counts:
            summary = ", ".join(f"{status} {counts[status]}" for status in STATUSES
                                if counts[status])
            print(f"  {category:<9} {summary}")
    print()

    def line(label, count):
        print(f"{label:<11}{count:5d} / {total} ({100 * count / total:.2f}%)")

    line("Named:", len(rows))
    line("Understood:", sum(1 for row in rows if row["status"] != "classified"))
    platform = sum(1 for row in rows if row["status"] == "platform")
    print(f"{'':<11}(understood includes {platform} C runtime functions provided by the "
          "platform library)")
    line("Reimpl.:", sum(1 for row in rows if row["status"] in ("reimplemented", "verified")))
    line("Verified:", sum(1 for row in rows if row["status"] == "verified"))
    line("Platform:", platform)
    others = total - platform
    verified = sum(1 for row in rows if row["status"] == "verified")
    print(f"Verified excluding the platform library: {verified} / {others} "
          f"({100 * verified / others:.2f}%)")

    import whole_game
    evidence = whole_game.classify()
    split = collections.Counter(e["category"] for e in evidence.values())
    print()
    print("Verified functions by whole-game evidence (re/whole_game_calls.csv):")
    print(f"  identical in a whole-game check: {split[whole_game.SEEN]}")
    print(f"  tests only (never called):       {split[whole_game.TESTS_ONLY]} "
          f"({sum(1 for e in evidence.values() if e['via'])} may run uncounted inside "
          "our replacements)")
    print(f"  no whole-game check yet:         {split[whole_game.UNMEASURED]}")
    print("  (list them: python tools/whole_game.py summary)")
    return 0


def names() -> int:
    _, rows = load_inventory()
    # the not-functions keep their labels in Ghidra too
    rows = sorted(rows + load_not_functions(), key=lambda row: row["address"])
    print(json.dumps([{"address": row["address"], "name": row["name"]} for row in rows],
                     indent=1))
    return 0


def main() -> int:
    commands = {"check": check, "stats": stats, "names": names}
    if len(sys.argv) != 2 or sys.argv[1] not in commands:
        print(__doc__)
        return 2
    return commands[sys.argv[1]]()


if __name__ == "__main__":
    sys.exit(main())
