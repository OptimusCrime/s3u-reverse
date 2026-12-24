"""python tools/x64_try.py <seconds> <launcher args...>: one bounded start of the
64-bit game under the game lock, its registry writes refused, then the log with named call stacks. (S3RE_TRY_WRITES=1: allowed, so the exit handlers run)"""
import bisect
import os
import re
import subprocess
import sys
import time

os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
sys.path.insert(0, 'tools')
import build_dirs
import game_lock
rows = []
for l in open('build/x64/bin/Release/s3re.map', errors='replace'):
    m = re.match(r'\s+\d+:[0-9a-f]+\s+(\S+)\s+([0-9a-f]{16})\s', l)
    if m: rows.append((int(m[2], 16), m[1]))
rows.sort(); starts = [r[0] for r in rows]
preferred = int(re.search(r'Preferred load address is ([0-9a-f]+)', open('build/x64/bin/Release/s3re.map', errors='replace').read(2000))[1], 16)
loaded = preferred
def name(v):
    v += preferred - loaded
    i = bisect.bisect_right(starts, v) - 1
    if v < preferred or v > starts[-1] + 0x10000: return None
    n = rows[i][1]; m = re.match(r'\?+([\w$?<>~]+@?\w*)', n)
    return '%s+%x' % ((m[1] if m else n)[:70], v - starts[i])
folder = os.path.abspath('build/x64/bin/Release'); log = folder + '/s3re.log'
build_dirs.bin_dir('x64/Release')
with game_lock.held('x64_try'):
    if os.path.exists(log): os.remove(log)
    p = subprocess.Popen([folder + '/s3re_launcher.exe', '--host', *([] if os.environ.get('S3RE_TRY_WRITES') == '1' else ['--registry-guard']), '--timeout', sys.argv[1], *sys.argv[2:]], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
    end = time.time() + int(sys.argv[1]) + 10; crashed = 0
    while p.poll() is None and time.time() < end:
        time.sleep(0.5)
        try: t = open(log, errors='replace').read()
        except OSError: t = ''
        if 'exception 0xc0000' in t or 'crash:' in t or 'Terminating the process' in t:
            crashed += 1
            if crashed > 3:
                m = re.search(r'\(pid (\d+)\)', t)   # the game this script started
                if m: subprocess.run(['taskkill', '/F', '/PID', m[1]], capture_output=True)
                break
    text = p.communicate(timeout=20)[0]
    class r: returncode = p.returncode; stdout = text; stderr = ''
print('exit', r.returncode, (r.stdout + r.stderr).strip().splitlines()[-1:])
out = []
m = re.search(r's3re.dll at ([0-9A-Fa-f]+)\)', open(log, errors='replace').read()) if os.path.exists(log) else None
if m: loaded = int(m[1], 16)
for l in open(log, errors='replace') if os.path.exists(log) else []:
    l = l.rstrip()[13:]
    if 'callers' in l:
        l = '   ' + ' < '.join(n for n in (name(int(x, 16)) for x in l.split('callers')[1].split()) if n)
    elif 'crash:   frame' in l:
        m = re.search(r's3re.exe\+([0-9a-f]+)', l); l = '      ' + (name(loaded + int(m[1], 16)) or l) if m else l
    out.append(l[:900])
first = next((i for i, l in enumerate(out) if 'exception 0xc0000' in l or 'crash:' in l), len(out))
print('\n'.join(out[max(0, first - 8):first + 14] if first < len(out) else out[-14:]))
