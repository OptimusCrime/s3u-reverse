#!/usr/bin/env python3
"""Whole-game check of the spells: every race casts each of its spells.

Usage: python tools/check_spells.py [--races roman,egyptian,asian,amazon]
                                    [--map-size 384] [--seed N] [--ticks N]
                                    [--spell-tick N] [--computers N]
                                    [--build B] [--no-coverage-log]

No recorded game reaches the spells (players get priests and mana only late
in a game), so the launcher's --spell-test TICK (src/s3re/tooling/spell_test.cpp)
gives every player with a castle mana and two priests at that tick and then
has it cast each of its race's eight spells with CastSpell commands, then
gives each a defender and an attacker catapult and sends the attacker at the
next player's defender (the catapults' shots, MapEffects::SpawnProjectile*),
in original mode exactly as in ours. --map FILE plays a map file's own
players instead of random maps.

Per race: a random map (s3re_launcher --random-map SIZE,0 --seed N
--race RACE --computers C --goods high --spell-test TICK, the determinism
trace on, --fast) is played once with the original code (--original) and
once with ours, each with --record-commands. PASS when the two traces are
identical (tools/compare_traces.py), the two recordings hold the same
commands at the same steps, and every player cast eight spells (the
"spell-test:" lines). Our run's s3re.log (the "calls" lines) is copied to
build/coverage-logs/spells_<race>-<size>-seed<N>.log and listed in
build/coverage-logs/index.tsv with its source name
"spells:<race> random <size>,0 seed <N>" (re/whole_game_calls.csv is not
written; --no-coverage-log skips the copy).

Every run takes the game lock (tools/game_lock.py). Exit code 0 if all
races passed.
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import check_random_map  # noqa: E402
import command_log  # noqa: E402
import crash_lines  # noqa: E402
import game_lock  # noqa: E402

RACES = ("roman", "egyptian", "asian", "amazon")
SPELL_FUNCTIONS = (
    "CGameData_ExecuteSpell", "CGameData_SpawnSpellEffects", "CGameData_HasManaForSpell",
    "CGameData_PayForSpell", "CGameData_SpellTransformLand", "CGameData_TransformTerrainAround",
    "CGameData_SpreadTerrainTransform", "CGameData_NextTransformTerrain",
    "CGameData_CanTerrainsBorder", "CGameData_IsTransformableTerrain",
    "CGameData_SpellCreateStones", "CGameData_SpellRevealSpot", "CGameData_SpellRevealMap",
    "CGameData_SpellBurnTrees", "CGameData_SpellAddFish", "CGameData_SpellHalveResources",
    "CGameData_SpellGrowCrops", "CGameData_SpellMarkSoldiers", "CGameData_SpellConvertSettlers",
    "CGameData_SpellTeleportEnemies", "CGameData_SpellGatherUnits",
    "CGameData_SpellDisarmBowmen", "CGameData_SpellConvertGoods", "CGameData_SpellGodlyGoods",
    "CGameData_SpellGoodsBan", "CGameData_SpellGoodsSummon", "CGameData_SpellTreeCurse",
    "CGameData_IsSpellTarget", "CGameData_ReleaseSpellTarget",
    "CGameData_CreateSevenTileUnit", "MapEffects_SpawnProjectile", "MapEffects_SpawnProjectile0",
    "MapEffects_SpawnProjectile1", "MapEffects_SpawnProjectile2", "CGameData_FindNearbyOwnCatapult")


def run_on_map(launcher, bin_dir, game_map, seed, ticks, extra, label):
    """One traced run on a map file (-map); (trace path, s3re.log text) or (None, log)."""
    before = set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv")))
    command = [launcher, "--trace-determinism", "--seed", str(seed), "--exit-after-ticks", str(ticks),
               "--timeout", str(120 + ticks // 3), *extra, "--", "-map", game_map]
    print(f"{label}: {game_map}, seed {seed}, {ticks} ticks", flush=True)
    with game_lock.held("check_spells"):
        result = subprocess.run(command, capture_output=True, text=True)
    time.sleep(2)  # trace file names have one-second resolution
    new = sorted(set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv"))) - before)
    log = open(os.path.join(bin_dir, "s3re.log"), encoding="utf-8", errors="replace").read()
    crash_lines.stop_on_crash(log)
    if result.returncode != 0 or len(new) != 1:
        print(result.stdout + result.stderr)
        print(f"run failed (exit code {result.returncode}, {len(new)} new trace file(s))")
        return None, log
    return new[0], log


# Bytes of command messages left out of the comparison: byte 3 and bytes
# 9..11 are uninitialized stack memory in many of the original's messages
# (they vary between runs; ours write 0), except where a command uses them:
# PlaceBuilding (1) bytes 9..10 (type, player), CastSpell (21) bytes 9..11,
# SetSettlerGroup (3) with one settler and MoveUnits (9) byte 9.
USED_TAIL = {0x01: (9, 10), 0x03: (9,), 0x09: (9,), 0x15: (9, 10, 11)}
# Known difference (docs/known_differences.md, AI::SendPrioritizeSite
# 0x58e510): PrioritizeSite (0xf5) bytes 6..7 are stack leftovers of the
# callers' frames, which are ours; seen 00 00 in the original, 0xcc 0xcc
# (Debug fill) in ours. Reported, not counted as a failure.
KNOWN_DIFFERENCES = {0xF5: (6, 7)}
# Messages without a payload whose bytes the original never writes
# (docs/known_differences.md, "Message and packet bytes the original
# never writes"): CLogicThread::Step's RevealMap (0xf1, sent when the
# Amazons' RevealMap spell runs out; ExecuteCommands reads no byte of it):
# bytes 4..7 seen as cc fc ea 07 in the original, zeros in ours.
# PlayerLost / PlayerWon (0xfc / 0xfd): byte 4 is the player, 5..7 can hold an
# older text in the original.
UNWRITTEN = {0xF1: (4, 5, 6, 7), 0xFC: (5, 6, 7), 0xFD: (5, 6, 7)}


def commands(path):
    """(step, message bytes with the unused ones zeroed) of every command."""
    result = []
    for step, dwords in command_log.read(path).commands:
        raw = bytearray(b"".join(d.to_bytes(4, "little") for d in dwords))
        raw[3] = 0
        keep = USED_TAIL.get(raw[1], ())
        for i in (9, 10, 11):
            if i < len(raw) and i not in keep:
                raw[i] = 0
        for i in UNWRITTEN.get(raw[1], ()) + KNOWN_DIFFERENCES.get(raw[1], ()):
            if i < len(raw):
                raw[i] = 0
        result.append((step, bytes(raw)))
    return result


def compare_recordings(a, b):
    ca, cb = commands(a), commands(b)
    if ca == cb:
        return True, f"{len(ca)} commands, identical"
    for i, (x, y) in enumerate(zip(ca, cb)):
        if x != y:
            return False, (f"{len(ca)} vs {len(cb)} commands; first difference at command {i}: "
                           f"{x[0]} {x[1].hex()} vs {y[0]} {y[1].hex()}")
    return False, f"{len(ca)} vs {len(cb)} commands (one is a prefix of the other)"


def write_coverage_log(log_text, name, source, seed, ticks, note):
    folder = os.path.join(ROOT, "build", "coverage-logs")
    os.makedirs(folder, exist_ok=True)
    path = os.path.join(folder, name)
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(log_text)
    index = os.path.join(folder, "index.tsv")
    rows = []
    if os.path.exists(index):
        rows = [line for line in open(index, encoding="utf-8").read().splitlines()
                if line and not line.startswith(name + "\t")]
    rows.append(f"{name}\t{source}\t{seed}\t{ticks}\t{note}")
    with open(index, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(rows) + "\n")
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--races", default=",".join(RACES))
    parser.add_argument("--map-size", type=int, default=384)
    parser.add_argument("--seed", type=int, default=1234)
    parser.add_argument("--ticks", type=int, default=1200)
    parser.add_argument("--spell-tick", type=int, default=300)
    parser.add_argument("--computers", type=int, default=1)
    parser.add_argument("--computer-race", choices=RACES,
                        help="the computer players' race (launcher --computer-race; default: drawn by the game)")
    parser.add_argument("--map", help="play this map file (-map, its own players and races) "
                                      "instead of random maps; --races is then ignored")
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--host", action="store_true", default=True,
                        help="our runs in s3re_host.exe (s3re_launcher --host); no coverage log")
    parser.add_argument("--no-coverage-log", action="store_true")
    args = parser.parse_args()

    bin_dir = build_dirs.bin_dir(args.build)
    launcher = os.path.join(bin_dir, "s3re_launcher.exe")
    if not os.path.exists(launcher):
        print(f"launcher not found: {launcher} (build first)")
        return 2
    work = os.path.join(bin_dir, "spell-check")
    os.makedirs(work, exist_ok=True)
    random_map = f"{args.map_size},0"

    all_ok = True
    races = [r.strip() for r in args.races.split(",") if r.strip()]
    if args.map:
        races = [None]
    for race in races:
        if args.map:
            map_stem = re.sub(r"[^A-Za-z0-9_-]+", "_", os.path.splitext(os.path.basename(args.map))[0])
            stem = f"spells-{map_stem}-seed{args.seed}"
        else:
            stem = f"spells-{race}-{args.map_size}-seed{args.seed}"
            if args.computer_race:
                stem += f"-vs-{args.computer_race}"
        traces, logs, recordings = [], [], []
        for label, mode in (("original", ["--original"]), ("ours", ["--host"] if args.host else [])):
            # The direct build (--build x86-direct/...) can't run the original.
            (launcher, run_dir) = build_dirs.launchers(args.build)[1 if "--original" in mode else 0]
            recording = os.path.join(work, f"{stem}-{label}.s3rec")
            if os.path.exists(recording):
                os.remove(recording)
            # --trace-skip-local-view: the map-effect table depends on drawing (MapEffect::
            # MakeDrawRecord 0x544100 sets an endless effect's duration to 0 when it is drawn,
            # trace v6), and the spells spawn many effects: two runs of ours differed there.
            extra = mode + ["--fast", "--trace-skip-local-view", "--spell-test", str(args.spell_tick),
                            "--record-commands", recording]
            if args.map:
                trace, log = run_on_map(launcher, run_dir, args.map, args.seed, args.ticks, extra,
                                        f"{map_stem} {label}")
            else:
                extra += ["--computers", str(args.computers), "--race", race, "--goods", "high"]
                if args.computer_race:
                    extra += ["--computer-race", args.computer_race]
                trace, log = check_random_map.run_game(launcher, run_dir, random_map, args.seed,
                                                       args.ticks, None, extra, f"{race} {label}")
            if trace is None:
                return 2
            copy = os.path.join(work, f"{stem}-{label}.tsv")
            shutil.copyfile(trace, copy)
            with open(os.path.join(work, f"{stem}-{label}.log"), "w", encoding="utf-8") as f:
                f.write(log)
            traces.append(copy)
            logs.append(log)
            recordings.append(recording)
            casts = re.findall(r"spell-test: tick \d+: player (\d+) casts slot (\d+) \(spell (\d+)\)", log)
            players = sorted({int(p) for p, _, _ in casts})
            print(f"    {label}: {len(casts)} casts by players {players}; "
                  f"spells {sorted({int(s) for _, _, s in casts})}")
            for line in log.splitlines():
                if "spell-test: player" in line:
                    print("     ", line.split("] ", 1)[-1])
        same_trace, report = check_random_map.same_traces(traces[0], traces[1])
        same_commands, command_report = compare_recordings(recordings[0], recordings[1])
        cast_counts = [len(re.findall(r"spell-test: tick \d+: player \d+ casts", log)) for log in logs]
        players = len(re.findall(r"spell-test: player \d+ \(race", logs[1]))
        casts_ok = players > 0 and cast_counts[0] == cast_counts[1] == 8 * players
        first, last = check_random_map.trace_ticks(traces[1])
        ok = same_trace and same_commands and casts_ok
        all_ok = all_ok and ok
        what = map_stem if args.map else race
        print(f"  {what}: traces {'identical' if same_trace else 'DIFFERENT'} "
              f"(ticks {first}..{last}); commands: {command_report}; casts {cast_counts} "
              f"({players} players) -> {'PASS' if ok else 'FAIL'}", flush=True)
        if not same_trace:
            print(report)
        calls = {m.group(1): int(m.group(2)) for m in re.finditer(r"\] calls (\S+) (\d+)", logs[1])}
        print("    spell functions called (ours): " +
              ", ".join(f"{n.replace('CGameData_', '')} {calls[n]}" for n in SPELL_FUNCTIONS
                        if calls.get(n)))
        missing = [n.replace("CGameData_", "") for n in SPELL_FUNCTIONS if not calls.get(n)]
        if missing:
            print("    not called: " + ", ".join(missing))
        if ok and not args.no_coverage_log and not args.host and calls:
            if args.map:
                source = f"spells:{args.map} seed {args.seed}"
                name = f"spells_{map_stem}-seed{args.seed}.log"
                who = f"the map's own players on {args.map}"
            else:
                vs = f" vs {args.computer_race}" if args.computer_race else ""
                source = f"spells:{race}{vs} random {random_map} seed {args.seed}"
                name = f"spells_{stem[len('spells-'):]}.log"
                who = f"you {race}, {args.computers} computer(s){vs}, high goods"
            path = write_coverage_log(
                logs[1], name, source, args.seed, last - first + 1,
                f"--spell-test {args.spell_tick}: every player ({who}) gets mana and two priests "
                f"and casts its race's 8 spells, then a catapult battle; original = ours (trace and commands)")
            print(f"    coverage log: {path} (source {source})")

    print("SPELL CHECK OK" if all_ok else "SPELL CHECK FAILED")
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main())
