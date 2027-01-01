#!/usr/bin/env python3
"""Menu check: scripted menu runs, the original against ours.

Usage: python tools/check_menus.py [--scripts menus,campaign,...] [--ticks N]
                                   [--only original|ours] [--original-twice]
                                   [--build B] [--screen-dump] [--keep-going]

Each script (src/s3re/tooling/menu_script.cpp, `s3re_launcher --menu-script
NAME`) clicks through the game's menus the way a player would, with the
game's own button and list functions, in a window (--windowed):

  menus      load-game dialog (both tabs), campaign -> nation selection ->
             campaign dialog, credits, the option button (twice, message
             boxes), the online help (ShellExecute intercepted), quit
  campaign   campaign -> the Romans -> first mission, N ticks
  tutorial   the tutorial button -> the first tutorial, N ticks
  load-save  load-game dialog -> "slot 1.sav" (--save), N ticks
  single-player  single player -> game setup -> map selection ("Single"
             tab, --map, default "Beginner I") -> launch dialog (race
             button, start) -> briefing -> the map, N ticks
  campaign-end, tutorial-end, single-player-end  the same, the game
             finished at --finish-at (after --give-up-at): the statistics,
             the campaign dialog again / the main menu, quit
  input-single-player  single-player with real input: mouse clicks,
             keys and typing as window messages to the game window (no
             desktop input), then the game with an --input-script
             (tools/input_scripts/single_player.txt), N ticks
  game-end   a `-map` game against one computer player in which the
             player demolishes its military buildings (--give-up-at) and
             later quits (--finish-at: FinishGame, as the quit
             confirmation's "yes"): the statistics dialog, the main menu,
             quit

Each script runs once with the original code (--original) and once with
ours, both under one game lock. The comparison: the screen hashes logged at
the script's screen steps (tools/screen_lines.py: the menus' back surface,
src/s3re/tooling/screen_hash.cpp) must be the same, and for scripts that
run a game the determinism traces must be identical (tools/compare_traces.py).
Both runs must reach the script's end. `--original-twice` runs the original
twice instead (are the screens stable?). The savegames in Save\\ are hashed
before and after (they must not change).

On PASS, the ours run's s3re.log (its "calls" lines) is copied to
build/coverage-logs/menu-<script>.log (source name menu:<script>); this
script does not write re/whole_game_calls.csv. Exit code 0 = every script
passed. Logs: <our program's folder>/menu-check/<script>-<mode>.log/.tsv.

--portable [PROGRAM]: ours is the portable program (docs/portable_plan.md), started by
tools/portable_launcher.py; its logs are in menu-check/ next to it. --kept-original DIR
takes the original's logs, traces and pictures from an earlier run's menu-check folder
instead of running it; without DIR, --portable takes evidence/menus (tools/evidence.py) or the newest log in any
worktree, and runs the original only when there is none (on Linux: fails). On Linux always so, on a screen of its own.
"""

import argparse
import glob
import hashlib
import os

import build_dirs
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import crash_lines  # noqa: E402
import game_lock  # noqa: E402
import screen_lines  # noqa: E402
import simulate  # noqa: E402
import virtual_screen  # noqa: E402

WINDOWS = sys.platform == "win32"

GAME_MAP = "Map\\MULTI\\384-2-Lakes.map"

# name: (launcher arguments, runs a game, screens that must be there)
SCRIPTS = {
    "menus": (["--menu-script", "menus"], False,
              ["main-menu", "load-game-saves", "load-game-campaigns", "nation-select",
               "campaign-roman", "option-box", "main-menu-last"]),
    "campaign": (["--menu-script", "campaign", "--seed", "4321"], True,
                 ["main-menu", "nation-select", "campaign-roman"]),
    "tutorial": (["--menu-script", "tutorial", "--seed", "4321"], True, ["main-menu"]),
    "load-save": (["--menu-script", "load-save"], True, ["main-menu", "load-game-saves"]),
    "single-player": (["--menu-script", "single-player", "--seed", "4321"], True,
                      ["main-menu", "map-select-single", "map-select-chosen", "game-setup", "game-launch",
                       "briefing"]),
    "campaign-end": (["--menu-script", "campaign-end", "--seed", "4321"], True,
                     ["campaign-roman", "game-stats", "campaign-after-game", "main-menu-after-game"]),
    "tutorial-end": (["--menu-script", "tutorial-end", "--seed", "4321"], True,
                     ["main-menu", "game-stats", "main-menu-after-game"]),
    "single-player-end": (["--menu-script", "single-player-end", "--seed", "4321"], True,
                          ["map-select-chosen", "game-launch", "briefing", "game-stats", "main-menu-after-game"]),
    "game-end": (["--menu-script", "game-end", "--seed", "4321", "--computers", "1"], True,
                 ["game-stats", "main-menu-after-game"]),
    # the single-player dialogs' Cancel buttons (map selection, setup, launch); no game runs.
    "cancels": (["--menu-script", "cancels"], False,
                ["main-menu", "map-select", "main-menu-after-map-cancel", "map-select-chosen", "game-setup",
                 "main-menu-after-setup-cancel", "game-launch", "after-launch-cancel"]),
    # what the other scripts leave out: the map list's scroll bar with the mouse, the game setup's
    # type buttons (the goods objective's question), the screen after a campaign's last mission,
    # the credits at the end of their music; no game runs.
    "leftovers": (["--menu-script", "leftovers"], False,
                  ["main-menu", "map-list", "map-list-down", "map-list-up", "map-list-page-down",
                   "map-list-line", "map-list-page-up", "game-setup", "goods-objective-box",
                   "game-setup-goods", "game-setup-duel", "game-setup-fixed", "campaign-end",
                   "main-menu-after-campaign", "campaign-end-asian", "main-menu-last"]),
    # single-player with real input (window messages, src/s3re/tooling/input_inject.cpp): mouse
    # clicks on the buttons, keys and characters in the edits, list box / list view / up-down /
    # dropdown clicks; then the game with tools/input_scripts/single_player.txt (clicks,
    # box selections, right-click orders, keys).
    "input-single-player": (["--menu-script", "input-single-player", "--seed", "4321",
                             "--input-script", os.path.join(ROOT, "tools", "input_scripts", "single_player.txt")],
                            True,
                            ["main-menu", "map-select", "map-select-single", "map-select-chosen",
                             "game-setup", "game-setup-dropdown", "game-setup-teams", "game-setup-teams-up",
                             "game-setup-after",
                             "game-launch", "game-launch-romans", "briefing"]),
}


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def save_hashes():
    return {p: sha256(p) for p in sorted(glob.glob(os.path.join(game_lock.game_dir(), "Save", "**", "*"),
                                                   recursive=True)) if os.path.isfile(p)}


def command(launcher, name, mode, args, screen_dir):
    extra, game, _ = SCRIPTS[name]
    cmd = [*launcher, "--windowed", "--window-pos", "0,0", "--window-title", f"s3re menu check {name} {mode}"]
    if mode == "original":
        cmd.append("--original")
    elif args.host:
        cmd.append("--host")
    cmd += extra
    if name == "load-save":
        cmd += ["--menu-save", args.save]
    if name.startswith("single-player") or name in ("input-single-player", "leftovers"):
        cmd += ["--menu-map", args.map]
    if screen_dir:
        cmd += ["--screen-dump", screen_dir]
    if game:
        cmd += ["--trace-determinism", "--fast"]
        if args.dump_tick:
            cmd += ["--dump-tick", args.dump_tick]
    if name.endswith("-end"):
        # The give-up's demolition makes an endless map effect; the draw
        # thread ends it when it first draws it (MapEffect::MakeDrawRecord
        # 0x544100 sets the duration to 0 in the world), so the map-effect
        # table depends on timing when the building is in view (tutorial,
        # campaign: two runs differed at tick 320 only, the dumps in that
        # table only). --trace-skip-local-view leaves it out of the hash.
        if game:
            cmd += ["--trace-skip-local-view"]
        cmd += ["--give-up-at", str(args.give_up_at), "--finish-at", str(args.finish_at),
                "--exit-after-seconds", str(args.seconds), "--timeout", str(args.seconds + 60)]
        if name == "game-end":
            cmd += ["--", "-map", GAME_MAP]
    elif game:
        cmd += ["--exit-after-ticks", str(args.ticks), "--exit-after-seconds", str(args.seconds),
                "--timeout", str(args.seconds + 60)]
    else:
        cmd += ["--exit-after-seconds", str(args.seconds), "--timeout", str(args.seconds + 60)]
    return cmd


def kept_original(name, args):
    """The menu-check folder with the original's log of an earlier run."""
    if args.kept_original:
        return args.kept_original
    for_good = os.path.join(build_dirs.main_checkout(), "evidence", "menus")
    if os.path.exists(os.path.join(for_good, f"{name}-original.log")):  # (tools/evidence.py)
        return for_good
    logs = [log for checkout in build_dirs.checkouts()
            for log in glob.glob(os.path.join(checkout, "build", "*", "bin", "*", "menu-check", f"{name}-original.log"))]
    return os.path.dirname(max(logs, key=os.path.getmtime)) if logs else None


def result_of(log_path, trace):
    log = open(log_path, encoding="utf-8", errors="replace").read()
    return {"log": log, "log_path": log_path, "trace": trace if trace and os.path.exists(trace) else None,
            "done": "menu-script: script '" in log and "' done" in log, "calls": "] calls " in log}


def run(launcher, bin_dir, work, name, mode, label, args):
    if mode == "original" and (args.kept_original or args.portable or not WINDOWS):
        folder = kept_original(name, args)
        path = os.path.join(folder or "", f"{name}-original")
        if os.path.exists(path + ".log"):
            print(f"  {label}: kept in {folder}")
            return result_of(path + ".log", path + ".tsv")
        if args.kept_original or not WINDOWS:
            print(f"  {label}: no log of an earlier run on Windows")
            return None
    if mode == "original":
        # The direct build can't run the original: the normal build does.
        launcher, bin_dir = build_dirs.launchers(args.build)[1]
        launcher = [launcher]
    screen_dir = None
    if args.screen_dump:
        screen_dir = os.path.join(work, f"{name}-{label}-screens")
        shutil.rmtree(screen_dir, ignore_errors=True)
        os.makedirs(screen_dir)
    cmd = command(launcher, name, mode, args, screen_dir)
    before = set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv")))
    print(f"  {label}: {' '.join(cmd[len(launcher):])}", flush=True)
    if args.portable and mode != "original":  # (its own registry, the same at every start)
        os.environ["S3RE_SETTINGS"] = os.path.join(work, "settings.txt")
        with open(os.environ["S3RE_SETTINGS"], "w", encoding="ascii") as f:
            f.write(simulate.SETTINGS + f'"Playername"="{args.player}"\n')
    started = time.time()
    result = subprocess.run(cmd, capture_output=True, text=True)
    elapsed = time.time() - started
    time.sleep(2)  # trace file names have one-second resolution
    log_path = os.path.join(work, f"{name}-{label}.log")
    shutil.copyfile(os.path.join(bin_dir, "s3re.log"), log_path)
    log = open(log_path, encoding="utf-8", errors="replace").read()
    new = sorted(set(glob.glob(os.path.join(bin_dir, "determinism-*.tsv"))) - before)
    trace = None
    if new:
        trace = os.path.join(work, f"{name}-{label}.tsv")
        shutil.move(new[-1], trace)
        for dump in glob.glob(new[-1][:-4] + "-world-*.bin"):
            tick = dump[len(new[-1]) - 4 + len("-world-"):-4]
            shutil.move(dump, os.path.join(work, f"{name}-{label}-world-{tick}.bin"))
    done = f"menu-script: script '{name}' done" in log
    calls = "] calls " in log
    print(f"    {elapsed:.0f} s, exit code {result.returncode}, script {'done' if done else 'NOT DONE'}, "
          f"{'call counts logged' if calls else 'no call counts'}, trace {'yes' if trace else 'no'}",
          flush=True)
    if not done:
        for line in log.splitlines():
            if "menu-script:" in line:
                last = line
        print("    last script line:", last.split("] ", 1)[-1] if "last" in locals() else "(none)")
    for line in crash_lines.crashes(log):
        print("    CRASH:", line)
        done = False
    if mode != "original" and result.returncode != 0:  # (a crash while it closes is in no log)
        print("    FAIL: the program ended with an error")
        done = False
    return {"log": log, "log_path": log_path, "trace": trace, "done": done, "calls": calls}


def trace_ticks(path):
    ticks = [int(line.split("\t")[1]) for line in open(path, encoding="utf-8", errors="replace")
             if line.startswith("T\t")]
    return (ticks[0], ticks[-1]) if ticks else (None, None)


def check(launcher, bin_dir, work, name, args):
    _, game, required = SCRIPTS[name]
    modes = ([("original", "original"), ("original", "original2")] if args.original_twice
             else [("original", "original"), ("ours", "ours")])
    if args.only:
        modes = [(args.only, args.only)]
    print(f"{name}:", flush=True)
    # One lock for the script's runs (two short runs), not one per run.
    with game_lock.held(f"check_menus {name}"):
        runs = [run(launcher, bin_dir, work, name, mode, label, args) for mode, label in modes]
    if None in runs:
        return False, runs
    for r, (_, label) in zip(runs, modes):
        for screen, value in screen_lines.parse(r["log"]):
            print(f"    {label} screen {screen}: {value}")
    if len(runs) == 1:
        return runs[0]["done"], runs
    a, b = runs
    ok = a["done"] and b["done"]
    same, report = screen_lines.compare(screen_lines.parse(a["log"]), screen_lines.parse(b["log"]), required)
    if args.portable:
        # Which missions were won comes from the coded values "Campaigns" of the user's registry, on the
        # portable program's first start from the installer's; without their "Seed" the original
        # decodes those with a random number too (GameConfig::ReadCampaigns 0x410370).
        others = [line for line in report if "DIFFERENT" in line and "load-game-campaigns:" not in line]
        if not same and not others and all("DIFFERENT" in line or "same" in line for line in report):
            same = True
            print("    (the won missions of load-game-campaigns are the user's own: not compared)")
    print("    screens: " + ("same" if same else "DIFFERENT"))
    for line in report:
        if "same" not in line:
            print("    " + line)
    ok = ok and same
    if game:
        if not (a["trace"] and b["trace"]):
            print("    a trace is missing")
            ok = False
        else:
            result = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "compare_traces.py"),
                                     a["trace"], b["trace"]], capture_output=True, text=True)
            first, last = trace_ticks(b["trace"])
            print(f"    traces ({first}..{last}): {'identical' if result.returncode == 0 else 'DIFFERENT'}")
            if result.returncode != 0:
                print(result.stdout[-3000:])
                ok = False
            if first is None:
                ok = False
    if not ok:
        # The next run overwrites the files: keep this one's for the search.
        kept = os.path.join(work, time.strftime(f"failed-%Y%m%d-%H%M%S-{name}"))
        os.makedirs(kept)
        for path in glob.glob(os.path.join(work, f"{glob.escape(name)}-*")):
            if os.path.isfile(path):
                shutil.copy2(path, kept)
        print(f"    logs and traces kept in {kept}")
    return ok, runs


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--scripts", default=",".join(SCRIPTS))
    parser.add_argument("--ticks", type=int, default=1000, help="game ticks for scripts that run a game")
    parser.add_argument("--give-up-at", type=int, default=300, help="game-end: the tick of the demolition")
    parser.add_argument("--finish-at", type=int, default=600,
                        help="game-end: the tick the game is finished (the quit confirmation's yes)")
    parser.add_argument("--seconds", type=int, default=420, help="time-out per run (--exit-after-seconds)")
    parser.add_argument("--save", default="slot 1.sav", help="load-save: the savegame (a name in Save\\)")
    parser.add_argument("--map", default="Beginner I", help="single-player: the map (Map\\SINGLE)")
    parser.add_argument("--only", choices=["original", "ours"])
    parser.add_argument("--original-twice", action="store_true")
    parser.add_argument("--screen-dump", action="store_true", help="also write the screens as BMP files")
    parser.add_argument("--build", default="portable/")
    parser.add_argument("--host", action="store_true", default=True,
                        help="our runs in s3re_host.exe (s3re_launcher --host); no coverage log")
    parser.add_argument("--dump-tick", help="--dump-tick N[,N...] for the game runs; the world dumps go to "
                                            "<script>-<label>-world-<tick>.bin next to the logs "
                                            "(compare with tools/diff_world_dumps.py)")
    parser.add_argument("--no-coverage-log", action="store_true")
    parser.add_argument("--portable", metavar="PROGRAM", nargs="?",
                        const=os.path.join(ROOT, "build", "portable", "bin", "s3re.exe") if WINDOWS else
                        simulate.DEFAULT_PROGRAM, help="ours is the portable program")
    parser.add_argument("--player", default="Guest",
                        help="with --portable: the player's name where the original ran (its registry's Playername)")
    parser.add_argument("--kept-original", metavar="DIR", help="the original's results of an earlier run")
    args = parser.parse_args()

    if not WINDOWS:
        args.portable = args.portable or simulate.DEFAULT_PROGRAM
    if args.portable:
        program = os.path.abspath(args.portable)
        bin_dir = os.path.dirname(program)
        launcher = [sys.executable, os.path.join(ROOT, "tools", "portable_launcher.py"), "--program", program]
        args.no_coverage_log = True
    else:
        program = os.path.join(build_dirs.bin_dir(args.build), "s3re_launcher.exe")
        bin_dir, launcher = os.path.dirname(program), [program]
    if not os.path.exists(program):
        print(f"program not found: {program} (build first)")
        return 2
    work = os.path.join(bin_dir, "menu-check")
    os.makedirs(work, exist_ok=True)
    names = [n.strip() for n in args.scripts.split(",") if n.strip()]
    for n in names:
        if n not in SCRIPTS:
            print(f"unknown script {n}; known: {', '.join(SCRIPTS)}")
            return 2

    before = save_hashes()
    results = {}
    try:
        for name in names:
            with virtual_screen.shown():
                ok, runs = check(launcher, bin_dir, work, name, args)
            results[name] = ok
            if ok and not args.only and not args.original_twice and not args.host and not args.no_coverage_log:
                out_dir = os.path.join(ROOT, "build", "coverage-logs")
                os.makedirs(out_dir, exist_ok=True)
                out = os.path.join(out_dir, f"menu-{name}.log")
                shutil.copyfile(runs[1]["log_path"], out)
                print(f"    coverage log (source menu:{name}): {out}")
    finally:
        after = save_hashes()
        saves_ok = before == after
        if not saves_ok:
            print("WARNING: files under Save\\ changed during the runs:")
            for p in sorted(set(before) | set(after)):
                if before.get(p) != after.get(p):
                    print("   ", p)
    print()
    for name, ok in results.items():
        print(f"  {name}: {'PASS' if ok else 'FAIL'}")
    all_ok = all(results.values()) and saves_ok and len(results) == len(names)
    print("MENU CHECK " + ("PASS" if all_ok else "FAILED"))
    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main())
