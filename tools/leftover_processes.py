"""Lists processes a session or agent may have left running (CLAUDE.md
"Background work"): shells (bash.exe), Python, the game and our programs
(S3.EXE, s3re_launcher, s3re_host, lobbyserver) and builds (cmake, MSBuild, cl).

Run it before reporting that work is finished or that nothing is running,
and after TaskStop (on Windows TaskStop can end a task's wrapper and leave
the shell inside it alive). A shell's own command isn't visible from
outside (Claude Code passes it in an environment variable); match its
start time against the task list or the transcript if one is left.

usage: python tools/leftover_processes.py [--min-age MINUTES]
Exit code 1 when any such process (other than this script and the shell
running it) is older than --min-age (default 0)."""

import argparse
import datetime
import json
import os
import subprocess
import sys

WATCHED = ("bash.exe", "python.exe", "S3.EXE", "s3re_launcher.exe", "s3re_host.exe", "s3re.exe", "cmake.exe",
           "MSBuild.exe", "cl.exe", "ninja.exe", "timeout.exe",
           "lobbyserver.exe")


def processes():
    script = ("Get-CimInstance Win32_Process | Select-Object ProcessId, ParentProcessId, Name, "
              "@{n='Created';e={$_.CreationDate.ToString('o')}}, CommandLine | ConvertTo-Json -Compress")
    out = subprocess.run(["powershell", "-NoProfile", "-Command", script], capture_output=True, text=True,
                         check=True).stdout
    return json.loads(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--min-age", type=float, default=0, help="only processes older than this many minutes")
    args = parser.parse_args()
    table = processes()
    by_id = {p["ProcessId"]: p for p in table}
    # This script, and the shells that started it, don't count.
    own = set()
    pid = os.getpid()
    while pid in by_id and pid not in own:
        own.add(pid)
        pid = by_id[pid]["ParentProcessId"]
    now = datetime.datetime.now(datetime.timezone.utc)
    left = []
    for p in table:
        if p["Name"] not in WATCHED or p["ProcessId"] in own:
            continue
        created = datetime.datetime.fromisoformat(p["Created"][:26] + p["Created"][-6:])
        minutes = (now - created).total_seconds() / 60
        if minutes >= args.min_age:
            left.append((minutes, p))
    for minutes, p in sorted(left, key=lambda x: -x[0]):
        command = (p.get("CommandLine") or "").replace("\n", " ")
        print(f"{p['ProcessId']:>6} parent {p['ParentProcessId']:>6} {minutes:7.1f} min  {p['Name']:<18} "
              f"{command[:110]}")
    print(f"{len(left)} process(es) left" if left else "nothing left running")
    return 1 if left else 0


if __name__ == "__main__":
    sys.exit(main())
