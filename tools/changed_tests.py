"""The in-process tests that belong to the files changed since a commit.

    python tools/changed_tests.py [commit] [--headers]

Prints a filter for `s3re_launcher --test` with the exact names of the tests
in every changed .cpp file and the *_tests.cpp beside it (default commit:
HEAD, so the uncommitted work); --headers adds the files that include a
changed header directly. Use this for a batch instead of a filter typed by
hand: a test's name need not contain its function's (2026-12-16, a wrong
offset went unnoticed because the filter missed the one test that covers it).
"""

import glob
import os
import re
import subprocess
import sys

args = [a for a in sys.argv[1:] if not a.startswith('--')]
base = args[0] if args else 'HEAD'
f=subprocess.run(['git','diff','--name-only',base,'--','src/s3re'],capture_output=True,text=True).stdout.split()
f+=subprocess.run(['git','ls-files','-o','--exclude-standard','src/s3re'],capture_output=True,text=True).stdout.split()
hdr=[p for p in f if p.endswith('.h')];S=set(p for p in f if p.endswith('.cpp'))
for p in list(S):
    t=p[:-4]+'_tests.cpp'
    if os.path.exists(t):S.add(t)
if '--headers' in sys.argv:
    for c in glob.glob('src/s3re/**/*.cpp',recursive=True):
        c=c.replace('\\','/');t=open(c,encoding='utf8').read()
        if any('"'+h[len('src/s3re/'):]+'"' in t for h in hdr):S.add(c)
N=set()
for p in S:
    if os.path.exists(p):N|=set(re.findall(r'S3RE_TEST\((\w+)\)',open(p,encoding='utf8').read()))
print('|'.join(sorted(N)))
print(len(S),'files',len(N),'tests',file=sys.stderr)
