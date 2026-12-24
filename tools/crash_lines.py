"""Access violations in a run's s3re.log ("crash: access violation ...", crash_log.cpp).

The game catches them in its threads and often goes on, so a whole-game check can
end with the same trace and screens after one (2026-12-24, the tooltip label in the
64-bit build). Every whole-game check of our program fails on them.
"""
import sys


def crashes(log):
    return [line for line in log.splitlines() if "crash: access violation" in line]


def stop_on_crash(log):
    """Ends the check with exit code 3 if our run crashed anywhere."""
    lines = crashes(log)
    if lines:
        print(f"CHECK FAILED: {len(lines)} access violation(s) in our run's s3re.log, the first:\n    {lines[0]}")
        sys.exit(3)
