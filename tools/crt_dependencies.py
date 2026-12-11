#!/usr/bin/env python3
"""Which C runtime functions the game depends on (re/crt_dependencies.md).

Splits the inventory's category-crt rows into
  candidates  functions whose behaviour the game or our replacements depend
              on: verified like game code (they keep their status), and
  platform    the rest (startup, heap internals, locking, file and console
              I/O internals, locale, SEH runtime, iostream internals):
              status `platform`, the standalone build uses the platform's
              C library.

Rule (from the call graph in build/s3.asm, docs/tools/analysis.md):
  1. every crt function referenced (call, jmp or address operand) from a
     function that isn't crt (game, watcom, stl, thirdparty, compiler, or a
     function without an inventory row) is a candidate;
  2. so is every crt function those reach through crt-internal calls,
     except through OS-facing ones: a crt function whose note says it
     calls a Win32 API, or one of the runtime-internal names in
     PLATFORM_NAME, stops the walk (and is not added by it);
  3. named rows (identified/verified) stay candidates unless their name is
     in PLATFORM_NAME; verified rows always stay;
  4. (until the final round s3, 2026-12-09: trivial functions kept status
     identified; now they follow rules 1-3 and 5 like the rest);
  5. the functions in DECIDED are platform by decision (libs-r11 / r12, with the
     group's reason in their note; re/crt_dependencies.md "Decided"): they
     are not candidates even when game code calls them, and the walk stops
     at them like at OS-facing ones.

Commands:
  report   print the split (default)
  apply    write status `platform` into re/functions.csv for the rest
"""

import bisect
import collections
import csv
import pathlib
import re
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import inventory  # noqa: E402

ASM = inventory.ROOT / "build" / "s3.asm"
PLATFORM_NAME = re.compile(
    r"^(IOS_|ios::|streambuf|strstreambuf|__global_unwind|__local_unwind|__abnormal_term|"
    r"__NLG_|__exit|__amsg_exit|WinMainCRTStartup|__nh_malloc|__fclose_lk|__freebuf|"
    r"__CallSettingFrame|__startOneArg|AtexitReg|StaticDtorReg|atexit$|__CxxThrowException|"
    r"exception::|__EH_prolog|_chkstk|__setjmp3|_longjmp|ImportThunk|_malloc$)")
NOTE = ("Platform library (2026-11-27, re/crt_dependencies.md): not referenced from game or "
        "library code nor reached from a behaviour-relevant CRT function; the standalone build "
        "uses the platform C library.")
# Platform by decision (libs-r11, 2026-11-29): game code calls these, but what
# they do is the operating system's or the C library's standard behaviour,
# which the standalone build takes from the platform: {address: (name or
# None to keep the row's name, group)}.
DECIDED_GROUPS = {
    "iostream": "the old iostream library (MSVCIRT): the config reader App_sub_405e50 / 0x410da0, "
                "CEventFile (-record/-play) and the crash text of CStructuredException::Describe "
                "use it as a standard stream library",
    "stdio": "C stdio file I/O (fopen/fread/fseek/ftell/fprintf/fclose and their internals): the "
             "contents read or written are the files', the standalone build uses the platform's stdio",
    "system": "the operating system through the C runtime (file system, processes, threads, exit, "
              "signals, locks, errno)",
    "locale": "code-page dependent multi-byte / wide character conversion and classification: the "
              "result depends on the system's ANSI code page",
    "time": "the system clock and time zone (time, localtime, gmtime, asctime, tz set-up): values "
            "come from the operating system",
    "math": "the x87 math library (pow and its error handling): only libpng's gamma code calls pow, "
            "which the game never reaches (re/picture_code.md)",
    "heap": "the heap itself (HeapAlloc / HeapFree and the small-block heap): which addresses blocks get "
            "is the system's; the verified entry points operator new / delete and malloc call it at its "
            "address (libs-r12)",
}
DECIDED = {
    **{a: (None, "iostream") for a in (
        0x61c4f0, 0x61c6b2, 0x61c6db, 0x61c88b, 0x61cb9e, 0x61cc17, 0x61ccc8, 0x61cd79, 0x61cdba,
        0x61d1b5, 0x61d1c0, 0x61d1cb, 0x61d28c, 0x61d29f, 0x61d2f2, 0x61d34a, 0x61d3c2, 0x61d42a,
        0x61d496, 0x61d500, 0x61d548, 0x61d7dd, 0x61daae, 0x61db5c, 0x61db6f, 0x61dc13, 0x61dc8f,
        0x61cb23)},  # final round s3: the empty destructor of the static Iostream_init objects
    0x621543: ("fopen", "stdio"), 0x621512: ("_fsopen", "stdio"), 0x621459: ("fclose", "stdio"),
    0x62166d: ("fread", "stdio"), 0x62169c: ("_fread_lk", "stdio"), 0x621810: ("ftell", "stdio"),
    0x621832: ("_ftell_lk", "stdio"), 0x621993: ("fseek", "stdio"), 0x6219bf: ("_fseek_lk", "stdio"),
    0x6214d6: ("fprintf", "stdio"), 0x622af6: ("_fflush_lk", "stdio"), 0x622b24: ("_flush", "stdio"),
    0x622b89: ("_flsall", "stdio"), 0x62839f: ("_filbuf", "stdio"), 0x624b98: ("_flsbuf", "stdio"),
    0x6280b0: ("_stbuf", "stdio"), 0x62813d: ("_ftbuf", "stdio"), 0x628167: ("_openfile", "stdio"),
    0x62b7c5: ("_getbuf", "stdio"), 0x62b809: ("_isatty", "stdio"), 0x62c1af: ("_ungetc_lk", "stdio"),
    0x622dab: ("_write", "stdio"), 0x622f9b: ("_read", "stdio"), 0x6231d9: ("_lseek", "stdio"),
    0x61f2d0: ("rename", "system"), 0x61f874: ("_access", "system"), 0x621556: ("_mkdir", "system"),
    0x6210de: ("_findfirst", "system"), 0x6211ab: ("_findnext", "system"),
    0x621273: ("_findclose", "system"), 0x61f2fe: ("_execl", "system"), 0x62553f: ("_execve", "system"),
    0x62567f: (None, "system"), 0x620814: ("_spawnl", "system"), 0x627d28: ("_spawnve", "system"),
    0x627e71: (None, "system"), 0x62bb74: ("_cenvarg", "system"), 0x61f097: ("exit", "system"),
    0x62279a: ("_beginthreadex", "system"), 0x620001: ("setlocale", "system"),
    0x6244ac: ("terminate", "system"), 0x62af90: ("abort", "system"), 0x62d333: ("raise", "system"),
    0x62d4b5: ("siglookup", "system"), 0x61e6e3: ("std::_Lockit::_Lockit", "system"),
    0x61e77f: ("std::_Lockit::~_Lockit", "system"), 0x62552d: ("_errno", "system"),
    0x625536: ("__doserrno", "system"),
    0x62079d: ("mblen", "locale"), 0x620677: (None, "locale"), 0x622308: ("wcstombs", "locale"),
    0x622587: ("mbstowcs", "locale"), 0x622543: ("_mbsnbcnt", "locale"), 0x61febf: (None, "locale"),
    0x61f783: ("_mbsrchr", "locale"), 0x62b8f4: ("_mbschr", "locale"), 0x6256cf: ("_isctype", "locale"),
    0x61fe44: ("iswctype", "locale"), 0x61fe38: ("iswascii", "locale"),
    0x61f6a7: ("time", "time"), 0x61f547: ("localtime", "time"), 0x61f455: ("asctime", "time"),
    0x61f51f: (None, "time"), 0x625d06: ("gmtime", "time"), 0x625744: ("__tzset", "time"),
    0x6259f9: ("_isindst", "time"), 0x625a1a: ("_isindst_lk", "time"), 0x625bc6: ("cvtdate", "time"),
    0x621293: (None, "time"),
    0x621da0: ("pow", "math"), 0x621dc2: (None, "math"), 0x621f95: (None, "math"),
    0x62a640: (None, "math"), 0x62a6a0: (None, "math"), 0x62a6b5: (None, "math"),
    0x62a73e: (None, "math"), 0x62a789: (None, "math"), 0x62a82c: (None, "math"),
    0x62a95c: (None, "math"), 0x62d174: (None, "math"), 0x62d2a1: (None, "math"),
    0x621b7e: ("free", "heap"), 0x622199: ("calloc", "heap"),
}
DECIDED_NOTE = "Platform library by decision ({round}, re/crt_dependencies.md \"Decided\"): {reason}."
DECIDED_ROUND = {"heap": "libs-r12"}  # the others: libs-r11
INSTRUCTION = re.compile(r"^  ([0-9A-F]{8}): \w+\s+(.*)$")
OPERAND = re.compile(r"\b0?([0-9A-F]{6,8})h?\b")


def split():
    starts = sorted(inventory.load_baseline())
    _, rows = inventory.load_inventory()
    inv = {int(r["address"], 16): r for r in rows}
    crt = {a for a, r in inv.items() if r["category"] == "crt"}

    def owner(address):
        i = bisect.bisect_right(starts, address) - 1
        return starts[i] if i >= 0 else None

    callers = collections.defaultdict(set)
    for line in ASM.open(encoding="latin-1"):
        m = INSTRUCTION.match(line)
        if not m:
            continue
        for operand in OPERAND.findall(m.group(2)):
            target = int(operand, 16)
            if target in crt:
                o = owner(int(m.group(1), 16))
                if o is not None and o != target:
                    callers[target].add(o)

    def is_crt(a):
        return a in inv and inv[a]["category"] == "crt"

    def os_facing(a):
        return (a in DECIDED or bool(PLATFORM_NAME.match(inv[a]["name"]))
                or " calls " in inv[a]["notes"])

    direct = {t for t, cs in callers.items() if any(not is_crt(c) for c in cs) and t not in DECIDED}
    callees = collections.defaultdict(set)
    for t, cs in callers.items():
        for c in cs:
            if c in crt:
                callees[c].add(t)
    keep = set(direct)
    todo = [a for a in direct if not os_facing(a)]
    while todo:
        for g in callees.get(todo.pop(), ()):
            if g not in keep and not os_facing(g):
                keep.add(g)
                todo.append(g)
    keep |= {a for a in crt if inv[a]["status"] == "verified"
             or (inv[a]["status"] == "identified" and not PLATFORM_NAME.match(inv[a]["name"])
                 and a not in DECIDED)}
    return rows, inv, crt, direct, keep


def main() -> int:
    command = sys.argv[1] if len(sys.argv) > 1 else "report"
    rows, inv, crt, direct, keep = split()
    platform = crt - keep
    print(f"crt rows {len(crt)}: candidates {len(keep)} (referenced from non-crt code "
          f"{len(direct)}), platform {len(platform)}")
    if command == "report":
        for a in sorted(keep):
            print(f"  candidate 0x{a:08x} {inv[a]['name']}{' (direct)' if a in direct else ''}")
        return 0
    if command != "apply":
        print(__doc__)
        return 2
    for a in platform:
        row = inv[a]
        if row["status"] == "platform":
            continue
        assert row["hook"] == "none" and row["status"] in ("classified", "identified"), row
        row["status"] = "platform"
        note = NOTE
        if a in DECIDED:
            name, group = DECIDED[a]
            decided_in = DECIDED_ROUND.get(group, "libs-r11")
            note = DECIDED_NOTE.format(round=decided_in, reason=DECIDED_GROUPS[group])
            if name and name != row["name"]:
                note = f"Named {name} ({decided_in}). Was {row['name']}. {note}"
                row["name"] = name
        row["notes"] = f"{note} {row['notes']}" if a in DECIDED else (
            f"{row['notes']} {NOTE}" if row["notes"] else NOTE)
    with inventory.INVENTORY.open("w", encoding="utf-8", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=inventory.COLUMNS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    return 0


if __name__ == "__main__":
    sys.exit(main())
