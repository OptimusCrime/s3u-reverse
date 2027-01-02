#!/usr/bin/env python3
"""Starts the portable program (s3re) with the launcher's options on systems
without Windows, where s3re_launcher.exe doesn't run (docs/portable_plan.md).

Usage: python3 tools/portable_launcher.py --program FILE [--game-dir DIR]
           [launcher options] [-- <game arguments>]

The program next to which the log, the settings and the traces are written is
FILE itself. The options mean what they mean in src/launcher/launcher.cpp, and
become the same environment variables; one this table doesn't have is an error.
The exit code is the program's; 1 after --timeout seconds, as the launcher's.
"""

import os
import platform
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

SWITCHES = {"--trace-determinism": ("S3RE_TRACE", "determinism"), "--fast": ("S3RE_FAST", "1"),
            "--log-commands": ("S3RE_LOG_COMMANDS", "1"), "--lobby-patch": ("S3RE_LOBBY_PATCH", "1"),
            "--lobby-cleartext": ("S3RE_LOBBY_CLEARTEXT", "1"),
            "--windowed": ("S3RE_WINDOWED", "1"),
            "--stay-active": ("S3RE_STAY_ACTIVE", "1"), "--trace-skip-local-view": ("S3RE_TRACE_LOCAL_VIEW", "skip"),
            **{f"--lan-{name}": (f"S3RE_LAN_{name.upper().replace('-', '_')}", "1")
               for name in ("cells", "team-switch", "open-slot", "warp", "kick", "clan")}}
VALUES = {"--exit-after-ticks": "S3RE_EXIT_AFTER_TICKS", "--exit-after-seconds": "S3RE_EXIT_AFTER_SECONDS",
          "--dump-tick": "S3RE_DUMP_TICK", "--window-pos": "S3RE_WINDOW_POS", "--window-title": "S3RE_WINDOW_TITLE",
          "--menu-script": "S3RE_MENU_SCRIPT", "--menu-save": "S3RE_MENU_SAVE", "--menu-map": "S3RE_MENU_MAP",
          "--menu-mission": "S3RE_MENU_MISSION", "--screen-dump": "S3RE_SCREEN_DUMP",
          "--input-script": "S3RE_INPUT_SCRIPT", "--give-up-at": "S3RE_GIVE_UP_AT", "--finish-at": "S3RE_FINISH_AT",
          "--net-fixed-delay": "S3RE_NET_FIXED_DELAY", "--lan-address": "S3RE_LAN_ADDRESS",
          "--lan-computers": "S3RE_LAN_COMPUTERS", "--lan-humans": "S3RE_LAN_HUMANS",
          "--spell-test": "S3RE_SPELL_TEST", "--trade-test": "S3RE_TRADE_TEST", "--workshop-test": "S3RE_WORKSHOP_TEST",
          "--lobby-server": "S3RE_LOBBY_SERVER", "--lobby-logon": "S3RE_LOBBY_LOGON",
          "--lobby-password": "S3RE_LOBBY_PASSWORD", "--lobby-chat": "S3RE_LOBBY_CHAT", "--lobby-script": "S3RE_LOBBY_SCRIPT",
          "--simulation-version": "S3RE_SIMULATION_VERSION", "--save-at": "S3RE_SAVE_AT", "--save-dir": "S3RE_SAVE_DIR",
          "--network-relay": "S3RE_NETWORK_RELAY", "--network-relay-key": "S3RE_NETWORK_RELAY_KEY"}
LOBBY_ROLES = {"--lobby-host": ("S3RE_LOBBY_HOST", "lobbyhost"), "--lobby-join": ("S3RE_LOBBY_JOIN", "lobbyjoin")}
LAN_ROLES = {"--lan-host": "host", "--lan-join": "join"}  # (their value: the player's name)
GOODS = ["map", "low", "medium", "high"]
RACES = ["roman", "egyptian", "asian", "amazon"]
RANDOM_RACE = 0xFF
SETUP_RANDOM_MAP, SETUP_MAP_OPTIONS = 1, 2  # GameSetup::flags (src/common/recording_format.h)
SETUP_KEYS = ["size", "symmetry", "field0c", "map-seed", "goods", "race", "computers", "flags"]


def command_of(program):
    """The start of the command for a program; one for ARM64 on an Intel computer runs in
    qemu (tools/wsl_build.sh --arm64)."""
    arm64 = 0xB7  # e_machine of the ELF header
    with open(program, "rb") as f:
        header = f.read(20)
    if header[:4] == b"\x7fELF" and header[18] == arm64 and platform.machine() != "aarch64":
        return ["qemu-aarch64", "-L", "/usr/aarch64-linux-gnu", program]
    return [program]


def fail(text):
    sys.exit(f"portable_launcher: {text}")


def game_dir():
    """S3RE_GAME_DIR, or the installation in the checkout."""
    return os.environ.get("S3RE_GAME_DIR") or os.path.join(ROOT, "Settlers3Ultimate")


def recording_header(path):
    """The lines before the first command of a version 4 recording."""
    header = {}
    with open(path, encoding="latin-1") as f:
        if f.readline().strip() != "s3re-recording 4":
            fail(f"not a text recording (version 4): {path}")
        for line in f:
            line = line.split("#")[0].strip()
            if line and not line[0].isalpha():
                break
            if line:
                key, _, value = line.partition(" ")
                header[key] = value.strip()
    return header


def parse(arguments):
    """(options by name, game arguments)"""
    options, i = {}, 0
    while i < len(arguments):
        name = arguments[i]
        if name == "--":
            return options, arguments[i + 1:]
        if name in SWITCHES or name in LOBBY_ROLES or name == "--host":
            options[name] = True
            i += 1
            continue
        if name not in VALUES and name not in LAN_ROLES and name not in ("--program", "--game-dir", "--timeout", "--seed", "--load-save",
                                               "--random-map", "--goods", "--race", "--computers", "--computer-race",
                                               "--replay-commands"):
            fail(f"unknown option {name}")
        if i + 1 == len(arguments):
            fail(f"{name} needs a value")
        options[name] = arguments[i + 1]
        i += 2
    return options, []


def main():
    options, game_arguments = parse(sys.argv[1:])
    if "--program" not in options:
        fail("--program is missing")
    program = os.path.abspath(options["--program"])
    folder = os.path.abspath(options.get("--game-dir") or game_dir())
    environment = {k: v for k, v in os.environ.items() if not k.startswith("S3RE_") or k in (
        "S3RE_SIMULATE", "S3RE_SETTINGS", "S3RE_SOUND_DUMP", "S3RE_OWN_SOUND") or k.startswith("S3RE_NETWORK_")}
    for name, (variable, value) in SWITCHES.items():
        if name in options:
            environment[variable] = value
    for name, variable in VALUES.items():
        if name in options:
            environment[variable] = options[name]
    for name, role in LAN_ROLES.items():
        if name in options:
            environment.update(S3RE_LAN_ROLE=role, S3RE_LAN_NAME=options[name])
    for name, (variable, role) in LOBBY_ROLES.items():  # (the setup and the waiting room as in a LAN game)
        if name in options:
            environment.update({variable: "1", "S3RE_LAN_ROLE": role})

    if "--computer-race" in options:
        environment["S3RE_COMPUTER_RACE"] = str(RACES.index(options["--computer-race"]))

    seed = options.get("--seed")
    setup = dict.fromkeys(SETUP_KEYS, 0)
    setup["race"] = RANDOM_RACE
    chosen = [n for n in ("--random-map", "--goods", "--race", "--computers") if n in options]
    has_map = any(a.lower() == "-map" for a in game_arguments)
    if "--replay-commands" in options:
        if chosen or "--load-save" in options:
            fail(f"--replay-commands: {', '.join(chosen) or '--load-save'} can't be combined with it")
        recording = os.path.abspath(options["--replay-commands"])
        environment["S3RE_REPLAY_COMMANDS"] = recording
        header = recording_header(recording)
        if int(header["seed"]) <= 0xFFFF:
            if seed is not None and int(seed, 0) != int(header["seed"]):
                fail(f"--seed differs from the recording's seed {header['seed']}")
            seed = header["seed"]
        elif seed is None:
            fail("the recording doesn't know its seed: give --seed")
        setup.update((k, int(v)) for k, v in (part.split("=") for part in header.get("setup", "").split()))
        if has_map:
            given = game_arguments[[a.lower() for a in game_arguments].index("-map") + 1]
            if given.lower() != header["map"].lower():
                fail(f"-map differs from the recording's map {header['map']}")
        elif header["map"]:
            game_arguments += ["-map", header["map"]]
            has_map = True
    elif chosen:
        setup["flags"] = SETUP_RANDOM_MAP if "--random-map" in options else SETUP_MAP_OPTIONS
        if "--random-map" in options:
            values = [int(v, 0) for v in options["--random-map"].split(",")]
            setup.update(zip(("size", "symmetry", "field0c"), values))
            if seed is None:
                fail("--random-map needs --seed here")
        elif not has_map:
            fail("--goods, --computers and --race need --random-map or -- -map <file>")
        if "--goods" in options:
            setup["goods"] = GOODS.index(options["--goods"])
        if "--race" in options:
            setup["race"] = RACES.index(options["--race"])
        setup["computers"] = int(options.get("--computers", 0))

    if "--load-save" in options:
        if has_map or chosen:
            fail("--load-save can't be combined with -map or a game setup")
        source = options["--load-save"]
        if not os.path.exists(source):
            source = os.path.join(folder, "Save", source)
        # A copy: the user's savegames are never opened by the game.
        copy = os.path.join(os.path.dirname(program), "s3re-loaded.sav")
        shutil.copyfile(source, copy)
        environment["S3RE_LOAD_SAVE"] = copy
        game_arguments += ["-map", copy.replace("/", "\\")]
    if setup["flags"] & SETUP_RANDOM_MAP:
        setup["map-seed"] = int(seed, 0)
        if not has_map:  # (the player setup comes from this file, the landscape doesn't)
            game_arguments += ["-map", "Map\\MULTI\\384-2-Lakes.map"]
    if setup["flags"]:
        environment["S3RE_RANDOM_MAP"] = ",".join(str(setup[k]) for k in SETUP_KEYS)
    if seed is not None:
        environment["S3RE_SEED"] = seed
    environment["S3RE_HOST_IMAGE"] = os.path.join(folder, "S3.EXE")
    try:
        code = subprocess.run([*command_of(program), *game_arguments], cwd=folder, env=environment,
                              timeout=int(options["--timeout"]) if "--timeout" in options else None).returncode
    except subprocess.TimeoutExpired:
        print("portable_launcher: timeout reached, program killed", file=sys.stderr)
        return 1
    if code < 0:
        print(f"portable_launcher: ended by signal {-code}", file=sys.stderr)
        return 128 - code
    if code > 0x7fffffff:  # (a crash on Windows, 0xC0000005...; Python's own exit code would only be -1)
        print(f"portable_launcher: the program ended with 0x{code:08X}", flush=True)
        return 1
    return code


if __name__ == "__main__":
    sys.exit(main())
