#!/usr/bin/env python3
"""The messages of Windows' DirectPlay (src/s3re/host/directplay_messages.cpp, docs/original_network_plan.md,
stage 1), read and written. No game, no network, no window.

    python tools/check_directplay_messages.py [--program-dir FOLDER] [--seeds N] [--rounds N]
    python tools/check_directplay_messages.py --self-test

The first runs portable_directplay_check of the portable program (src/platform/directplay_messages_check.cpp)
with several seeds. A build with S3RE_CHECK=address or undefined also reports reads outside of a packet
and wrong calculations. Then the packets recorded from Windows' DirectPlay (tools/directplay_packets_recorded)
are read by portable_directplay_packets and must be written again byte by byte.

--self-test puts one mistake at a time into a copy of the code (a field left out, two swapped, a check of a
length missing), compiles it with both checks (clang++ or c++) and expects each to be found.

Exit code 0: all as expected.
"""

import argparse
import glob
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WINDOWS = sys.platform == "win32"
DEFAULT_FOLDER = (os.path.join(ROOT, "build", "portable", "bin") if WINDOWS else
                  os.path.join(ROOT, "build", "macos", "bin") if sys.platform == "darwin" else
                  os.path.expanduser("~/s3re/build/linux/bin"))
CODE = os.path.join("src", "s3re", "host", "directplay_messages.cpp")
CHECK = os.path.join("src", "platform", "directplay_messages_check.cpp")
SANITIZER = re.compile(r"runtime error|AddressSanitizer|UndefinedBehaviorSanitizer")

# name: the replacements (old text, new text), each found exactly once.
MISTAKES = {
    "two fields swapped when reading": [("    ping.from = in.U32();\n    ping.ticks = in.U32();\n",
                                         "    ping.ticks = in.U32();\n    ping.from = in.U32();\n")],
    "two fields swapped both ways": [("    ping.from = in.U32();\n    ping.ticks = in.U32();\n",
                                      "    ping.ticks = in.U32();\n    ping.from = in.U32();\n"),
                                     ("    out.U32(ping.from);\n    out.U32(ping.ticks);\n",
                                      "    out.U32(ping.ticks);\n    out.U32(ping.from);\n")],
    "dialect before command both ways": [
        ("    reading.command = in.U16();\n    message.dialect = in.U16();\n",
         "    message.dialect = in.U16();\n    reading.command = in.U16();\n"),
        ("            out.U16(static_cast<std::uint16_t>(std::decay_t<decltype(body)>::kCommand));\n"
         "            out.U16(message.dialect);\n",
         "            out.U16(message.dialect);\n"
         "            out.U16(static_cast<std::uint16_t>(std::decay_t<decltype(body)>::kCommand));\n")],
    "port with its low byte first both ways": [
        ("    const int port_high = in.U8();\n"
         "    address.port = static_cast<std::uint16_t>(port_high << 8 | in.U8());\n", "    address.port = in.U16();\n"),
        ("    out.U8(address.port >> 8);\n    out.U8(address.port & 0xff);\n", "    out.U16(address.port);\n")],
    "an undefined field not kept": [("    session.undefined_name = in.U32();\n", "    in.U32();\n")],
    "a player's data and addresses swapped both ways": [
        ("    player.provider_data = in.Block(provider_data);\n    player.data = in.Block(data);\n",
         "    player.data = in.Block(data);\n    player.provider_data = in.Block(provider_data);\n"),
        ("    out.Raw(player.provider_data);\n    out.Raw(player.data);\n",
         "    out.Raw(player.data);\n    out.Raw(player.provider_data);\n")],
    "a width of the mask in the wrong place both ways": [("kProviderDataWidth = 2", "kProviderDataWidth = 4"),
                                                         ("kDataWidth = 4", "kDataWidth = 2")],
    "offsets counted from the packet's start": [("        at_ = kHeaderSize + offset;\n", "        at_ = offset;\n")],
    "the length of a block not checked": [
        ("        if (!Has(size, Refusal::WrongLength)) return {};\n", "        if (!ok()) return {};\n")],
    "an offset not checked": [("offset < fixed || offset > packet_.size() - kHeaderSize", "offset < fixed")],
    "a text's end not checked": [("while (packet_.size() - end >= 2 && (", "while ((")],
    "a count not checked": [("        if (count > left() / 4) {\n", "        if (!ok()) {\n")],
}


def self_test():
    compiler = shutil.which("clang++") or shutil.which("c++")
    if not compiler:
        sys.exit("--self-test needs clang++ or c++")
    with open(os.path.join(ROOT, CODE), encoding="utf-8") as f:
        code = f.read()
    good = True
    with tempfile.TemporaryDirectory(prefix="s3re-mistakes-") as folder:
        copy, program = os.path.join(folder, "messages.cpp"), os.path.join(folder, "check")
        for name, changes in [("no mistake", []), *MISTAKES.items()]:
            text = code
            for old, new in changes:
                if text.count(old) != 1:
                    sys.exit(f"{name}: this place is not in {CODE} exactly once:\n{old}")
                text = text.replace(old, new)
            with open(copy, "w", encoding="utf-8") as f:
                f.write(text)
            subprocess.run([compiler, "-std=c++20", "-O1", "-g1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-I", os.path.join(ROOT, "src", "s3re"),
                            os.path.join(ROOT, CHECK), copy, "-o", program], check=True)
            try:
                result = subprocess.run([program, "1", "100"], capture_output=True, text=True, errors="replace", timeout=300)
            except subprocess.TimeoutExpired:
                print(f"{name}: no end after 5 minutes, WRONG")
                good = False
                continue
            output = result.stdout + result.stderr
            first = next((line.strip() for line in output.splitlines() if line.startswith("WRONG") or SANITIZER.search(line)),
                         "nothing")
            as_expected = (result.returncode == 0 and first == "nothing") if not changes else \
                (result.returncode != 0 and first != "nothing")
            print(f"{name}: {'as expected' if as_expected else 'NOT AS EXPECTED'}, found: {first[:110]}", flush=True)
            good &= as_expected
    print("DIRECTPLAY MESSAGES SELF-TEST " + ("PASS" if good else "FAILED"))
    return 0 if good else 1


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--program-dir", default=DEFAULT_FOLDER)
    parser.add_argument("--seeds", type=int, default=3)
    parser.add_argument("--rounds", type=int, default=2000)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        return self_test()
    program = os.path.join(os.path.abspath(args.program_dir), "portable_directplay_check" + (".exe" if WINDOWS else ""))
    good = True
    for seed in range(1, args.seeds + 1):
        result = subprocess.run([program, str(seed), str(args.rounds)], capture_output=True, text=True, errors="replace")
        reported = SANITIZER.search(result.stderr) is not None
        print(f"seed {seed}:\n{result.stdout.rstrip()}")
        if reported or result.returncode != 0:
            print(f"exit code {result.returncode}\n{result.stderr[:4000]}")
            good = False
    for recorded in sorted(glob.glob(os.path.join(ROOT, "tools", "directplay_packets_recorded", "*.txt"))):
        result = subprocess.run([program.replace("_check", "_packets"), recorded], capture_output=True, text=True, errors="replace")
        print(f"recorded from Windows, {os.path.basename(recorded)}: {result.stdout.splitlines()[-1]}")
        if result.returncode != 0 or SANITIZER.search(result.stderr):
            print("\n".join(line for line in result.stdout.splitlines() if "REFUSED" in line or "NOT EXACT" in line))
            good = False
    print("CHECK " + ("PASS" if good else "FAILED"))
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
