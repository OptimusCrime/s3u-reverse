"""lobby_frames::Cleanups with typed destructors: in the files that use
lobby_frames.h, `c.Push(kX, object)` / `PushIf(kX, ...)` / `Retarget(kX)`
-> `S3RE_CALL(kX, F)` where kX = S3RE_CODE(address, F) (in the file or the
lobby headers), and the throwers kThrowDataError / kThrowSyncError used as
values -> S3RE_CALL(k, Lobby_Throw...Error). The compiler then checks each
destructor against its object; a destructor that is not declared in the
file yet fails to build (add it with declare_callees.py's declarations).
cleanups.py [--write]"""
import collections
import os
import re
import subprocess
import sys

R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
os.chdir(R)
files = subprocess.run(['git', 'grep', '-lE', 'lobby_frames|lobby_session_handlers.h', '--', 'src/s3re'],
                       capture_output=True, text=True).stdout.split()
CODE = re.compile(r'\b(k\w+) = S3RE_CODE\((0x[0-9a-fA-F]+), ([\w:]+)\)')
shared = {}
for h in ['src/s3re/game/net/lobby_frames.h', 'src/s3re/game/net/lobby_session_handlers.h',
          'src/s3re/game/net/lobby_group_search.h']:
    for m in CODE.finditer(open(h, encoding='utf8').read()):
        shared[m[1]] = m[3]
shared['kThrowDataError'] = 'Lobby_ThrowDataError'
shared['kThrowSyncError'] = 'Lobby_ThrowSyncError'


def qualified(function):
    return 'msvc6::' + function if function.startswith('String_') else function


missing = collections.Counter()
edits = 0
for path in files:
    text = open(path, encoding='utf8').read()
    codes = dict(shared)
    codes.update({m[1]: m[3] for m in CODE.finditer(text)})

    def destructor(m):
        global edits
        k = m[2].split('::')[-1]
        if k not in codes:
            missing[(path, k)] += 1
            return m[0]
        edits += 1
        return f'{m[1]}S3RE_CALL({m[2]}, {qualified(codes[k])})'

    def thrower(m):
        global edits
        edits += 1
        return f'S3RE_CALL({m[1]}, {codes[m[1].split("::")[-1]]})'

    new = re.sub(r'(\.(?:Push|PushIf|Retarget)\(\s*)((?:lobby_frames::)?k\w+)\b(?!\s*\()', destructor, text)
    new = re.sub(r'(?<![\w(<])((?:lobby_frames::)?kThrow(?:Data|Sync)Error)\b(?!\s*=)(?!Address)', thrower, new)
    if new != text and '--write' in sys.argv:
        open(path, 'w', encoding='utf8', newline='\n').write(new)
print(edits, 'edits;', 'no S3RE_CODE for:', missing.most_common())
