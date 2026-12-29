#!/usr/bin/env python3
"""Whole-game check of saving during a run: the original and ours save the same game.

Usage: python tools/check_save_during_run.py [--from SAVE | --random-map SIZE,SYM]
                                             [--seed N] [--computers N]
                                             [--save-at N] [--ticks N]
                                             [--load-ticks N] [--original-twice]
                                             [--build B] [--no-coverage-log]

1. The game is played twice, once with the original code (--original) and
   once with ours (or twice with the original: --original-twice, to see
   what differs between two runs of the same code), from a savegame of the
   installation (--from, default "slot 1.sav": s3re_launcher --load-save, a
   copy) or on a random map (--random-map, --seed, --computers), with the
   determinism trace. At --save-at ticks (counted from the savegame's start
   tick) the launcher's --save-at / --save-dir (src/s3re/tooling/save_at.cpp)
   make the game save itself through its own code: "slot 3.sav", the eight
   slots' captions (ReadSaveSlotInfo), the multiplayer save "Multi\\temp.mps"
   committed to "Multi\\<GUID>.mps" (CommitMultiplayerSave), a second one
   discarded (DiscardMultiplayerTempSave). The files go to
   <our program's folder>/save-during-run/<run>/ (g_gameFolder redirected for
   the calls), never to the game's Save folder.
2. The traces must be identical, the "save-at:" results equal (the slot
   captions' dates are the save time and left out), and the saved files
   equal chunk by chunk outside the masked bytes (tools/savegame_diff.py: the
   save time, heap and stack leftovers, a new game's GUID).
3. Both saved "slot 3.sav" are loaded back (--load-save, each run its own
   code: the original's file with the original, ours with ours) and played
   --load-ticks ticks; the traces must be identical.

The game's Save folder is protected as by check_save.py (hash and backup of
every savegame, checked after the runs). Our runs' s3re.logs (the "calls"
lines) go to build/coverage-logs/ (save-during-run_<game>.log and
save-load-back_<game>.log, listed in index.tsv with their source names);
re/whole_game_calls.csv is not written. Every run takes the game lock. Exit
code 0 if everything matched.
"""

import argparse
import glob
import os
import re
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import build_dirs  # noqa: E402
import check_random_map  # noqa: E402
import check_save  # noqa: E402
import check_spells  # noqa: E402
import game_lock  # noqa: E402
import savegame_diff  # noqa: E402


def save_folder_state():
    """{path: (size, mtime)} of every file under the game's Save folder."""
    state = {}
    for path in glob.glob(os.path.join(game_lock.game_dir(), "Save", "**", "*"), recursive=True):
        if os.path.isfile(path):
            st = os.stat(path)
            state[path] = (st.st_size, st.st_mtime_ns)
    return state


def save_results(log):
    """The save-at: lines without the varying parts (folder, the captions' date)."""
    lines = []
    for line in log.splitlines():
        if "save-at:" not in line:
            continue
        text = line.split("save-at:", 1)[1].strip()
        text = re.sub(r"saving into .*", "saving into <folder>", text)
        text = re.sub(r'date "[^"]*"', 'date "<date>"', text)
        lines.append(text)
    return lines


def saved_files(folder):
    """{name: path} of the files a run saved (the GUID file as 'Multi\\<GUID>.mps')."""
    files = {}
    for path in glob.glob(os.path.join(folder, "Save", "**", "*"), recursive=True):
        if os.path.isfile(path):
            rel = os.path.relpath(path, os.path.join(folder, "Save"))
            if rel.lower().startswith("multi") and rel.lower() != os.path.join("multi", "temp.mps"):
                rel = os.path.join("Multi", "<GUID>.mps")
            files[rel] = path
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--from", dest="source", default="slot 1.sav",
                        help="savegame of the installation to start from (default 'slot 1.sav')")
    parser.add_argument("--random-map", help="start a random map SIZE,SYM instead")
    parser.add_argument("--seed", type=int, default=1234)
    parser.add_argument("--computers", type=int, default=2)
    parser.add_argument("--save-at", type=int, default=100)
    parser.add_argument("--ticks", type=int, default=300)
    parser.add_argument("--load-ticks", type=int, default=300)
    parser.add_argument("--original-twice", action="store_true")
    parser.add_argument("--build", default="x64/Release")
    parser.add_argument("--host", action="store_true", default=True,
                        help="our runs in s3re_host.exe (s3re_launcher --host); no coverage log")
    parser.add_argument("--no-coverage-log", action="store_true")
    args = parser.parse_args()

    coverage_log = not args.original_twice and not args.no_coverage_log and not args.host
    bin_dir = build_dirs.bin_dir(args.build)
    launcher = os.path.join(bin_dir, "s3re_launcher.exe")
    if not os.path.exists(launcher):
        print(f"launcher not found: {launcher} (build first)")
        return 2
    work = os.path.join(bin_dir, "save-during-run")
    os.makedirs(work, exist_ok=True)
    backup_dir = os.path.join(bin_dir, "save-check", "backup")
    hashes = check_save.back_up_saves(backup_dir)
    folder_before = save_folder_state()
    print(f"savegames protected by hash/backup: {len(hashes)}")

    if args.random_map:
        game = f"random-{args.random_map.replace(',', '-')}-seed{args.seed}"
        source_name = f"random {args.random_map} seed {args.seed}"
    else:
        save = os.path.join(game_lock.game_dir(), "Save", args.source)
        if not os.path.exists(save):
            print(f"savegame not found: {save}")
            return 2
        game = re.sub(r"[^A-Za-z0-9_-]+", "_", os.path.splitext(args.source)[0])
        source_name = args.source
    runs = ([("original-1", ["--original"]), ("original-2", ["--original"])] if args.original_twice
            else [("original", ["--original"]), ("ours", ["--host"] if args.host else [])])

    ok = True
    try:
        # 1. Play and save.
        traces, logs, folders = [], [], []
        for label, mode in runs:
            # The direct build (--build x86-direct/...) can't run the original.
            (launcher, run_dir) = build_dirs.launchers(args.build)[1 if "--original" in mode else 0]
            folder = os.path.join(work, f"{game}-{label}")
            shutil.rmtree(folder, ignore_errors=True)
            os.makedirs(folder)
            extra = mode + ["--fast", "--save-at", str(args.save_at), "--save-dir", folder]
            if args.random_map:
                extra += ["--computers", str(args.computers), "--goods", "high"]
                trace, log = check_random_map.run_game(launcher, run_dir, args.random_map, args.seed,
                                                       args.ticks, None, extra, label)
            else:
                trace, log = check_save.run_game(launcher, run_dir, save, args.ticks, extra, label)
            if trace is None:
                return 2
            copy = os.path.join(work, f"{game}-{label}.tsv")
            shutil.copyfile(trace, copy)
            with open(os.path.join(work, f"{game}-{label}.log"), "w", encoding="utf-8") as f:
                f.write(log)
            for line in save_results(log):
                print(f"    {line}")
            traces.append(copy)
            logs.append(log)
            folders.append(folder)
        same, report = check_save.same_traces(traces[0], traces[1])
        first, last = check_save.trace_ticks(traces[1])
        print(f"  traces {runs[0][0]} vs {runs[1][0]}: {'identical' if same else 'DIFFERENT'} "
              f"(ticks {first}..{last})")
        if not same:
            print(report)
        results = [save_results(log) for log in logs]
        same_results = results[0] == results[1] and any("done" in r for r in results[1])
        print(f"  save-at results: {'equal' if same_results else 'DIFFERENT'}")
        if not same_results:
            for x, y in zip(results[0], results[1]):
                if x != y:
                    print(f"    {x}\n    {y}")
        files = [saved_files(folder) for folder in folders]
        same_files = sorted(files[0]) == sorted(files[1]) and len(files[0]) > 0
        print(f"  saved files: {sorted(files[0])} / {sorted(files[1])}")
        for name in sorted(set(files[0]) & set(files[1])):
            file_ok, lines, _ = savegame_diff.compare(files[0][name], files[1][name],
                                                      keep_guid=not args.random_map)
            print(f"  {name}: {'identical (outside the masks)' if file_ok else 'DIFFERENT'}")
            for line in lines:
                print(f"    {line}")
            same_files = same_files and file_ok
        ok = same and same_results and same_files
        if ok and coverage_log:
            path = check_spells.write_coverage_log(
                logs[1], f"save-during-run_{game}.log", f"save-during-run:{source_name}", args.seed
                if args.random_map else "", last - first + 1,
                f"--save-at {args.save_at}: slot 3 saved, 8 slot captions read, multiplayer save "
                f"committed and a second one discarded (into a build folder); original = ours "
                f"(trace, results, saved bytes outside the masks)")
            print(f"  coverage log: {path}")

        # 3. Load the saved games back.
        slot = "slot 3.sav"
        if all(slot in f for f in files):
            load_traces, load_logs = [], []
            for (label, mode), f in zip(runs, files):
                (launcher, run_dir) = build_dirs.launchers(args.build)[1 if "--original" in mode else 0]
                trace, log = check_save.run_game(launcher, run_dir, f[slot], args.load_ticks,
                                                 mode + ["--fast"], f"load back {label}")
                if trace is None:
                    return 2
                copy = os.path.join(work, f"{game}-loadback-{label}.tsv")
                shutil.copyfile(trace, copy)
                load_traces.append(copy)
                load_logs.append(log)
            same_load, report = check_save.same_traces(load_traces[0], load_traces[1])
            lfirst, llast = check_save.trace_ticks(load_traces[1])
            print(f"  loaded back: {'identical' if same_load else 'DIFFERENT'} (ticks {lfirst}..{llast})")
            if not same_load:
                print(report)
            ok = ok and same_load
            if same_load and coverage_log:
                path = check_spells.write_coverage_log(
                    load_logs[1], f"save-load-back_{game}.log", f"save-load-back:{source_name}",
                    "", llast - lfirst + 1,
                    "the 'slot 3.sav' each code saved during the run, loaded back (--load-save) "
                    "with the same code; original = ours")
                print(f"  coverage log: {path}")
        else:
            print(f"  no {slot} to load back")
            ok = False
    finally:
        saves_ok = check_save.check_saves(hashes, backup_dir)
        folder_after = save_folder_state()
        if folder_after != folder_before:
            print("WARNING: the game's Save folder changed: "
                  f"{sorted(set(folder_after.items()) ^ set(folder_before.items()))}")
            saves_ok = False
        else:
            print(f"  the game's Save folder is unchanged ({len(folder_after)} files)")
    ok = ok and saves_ok
    print("SAVE-DURING-RUN CHECK OK" if ok else "SAVE-DURING-RUN CHECK FAILED")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
