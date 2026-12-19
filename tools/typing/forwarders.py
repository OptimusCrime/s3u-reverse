"""Calls through a local forwarding helper -> S3RE_CALL with the real signature.

A forwarding helper takes the function to call as an address among its
parameters and only calls it through a hand-written function type:

    std::uint32_t Ask(CGameData* world, std::uintptr_t address, std::uint32_t a) {
        return reinterpret_cast<World1Fn>(address)(world, nullptr, a);
    }
    ... Ask(world, CallAddress(S3RE_CALL(kCount, CGameData_Count)), player) ...

The call becomes `S3RE_CALL(kCount, CGameData_Count)(world, nullptr, player)`,
so the compiler checks every argument against the function's declaration.
The address argument may be `CallAddress(S3RE_CALL(a, F))`, `S3RE_CALL(a, F)`
or a code constant (`kX = S3RE_CODE(a, F)`). tools/typing/typecall.py does
the same for helpers that take the address first and pass `(self, nullptr,
rest)`; this one reads each helper's body, so the address may be anywhere
and the arguments may be reordered or wrapped (`static_cast<std::uint32_t>`,
`ArgWord`, `Arg`, packs `args...`).

A call is left alone (and counted with the reason) unless the values that
reach the function stay the same:
  - every forwarded argument converts to the declared parameter without a
    new reinterpret_cast (typecall.py's rules), and a helper parameter
    narrower than 32 bits must have the function's own parameter type;
  - the result: the call's value unused, or the function's declared result
    has the width of the helper's function type's result (so the same
    register bits are read) and converts to the type the caller used.
Helpers no longer called are deleted afterwards by unused_helpers.py; the
build decides the rest.

  python tools/typing/forwarders.py [--write] [--why] [PATH...]
"""
import collections
import os
import re
import subprocess
import sys
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tu import *  # noqa: F401,F403,E402
import chains  # noqa: E402
from chains import peel, qual_ok, down_ok, drops_const, isptr, isint, canon  # noqa: E402
import idiomatic  # noqa: E402

INTS = {T.UINT, T.INT, T.ULONG, T.LONG, T.USHORT, T.SHORT, T.UCHAR, T.SCHAR, T.CHAR_S, T.BOOL, T.ENUM}
NAMES = {'unsigned int': 'std::uint32_t', 'int': 'std::int32_t', 'unsigned short': 'std::uint16_t', 'short': 'std::int16_t',
         'unsigned char': 'std::uint8_t', 'signed char': 'std::int8_t'}
ADDRESS = re.compile(r'^(?:CallAddress\(\s*)?S3RE_CALL\(\s*([\w:]+)\s*,\s*([\w:]+)\s*\)\s*\)?$')
WRAPPER = re.compile(r'^(?:static_cast<[\w:\s]+>|ArgWord|Arg|Word|Dword)?\(?\s*(\w+)\s*\)?\s*(\.\.\.)?$')


def isnum(t):
    return canon(t).kind in INTS


def size(t):
    return canon(t).get_size()


def spell(t):
    s = canon(t).spelling
    m = re.match(r'(const )?([a-z ]+?)((?: ?\*(?: ?const)?)*)$', s)
    if m and m[2] in NAMES:
        s = (m[1] or '') + NAMES[m[2]] + m[3]
    s = re.sub(r' \*', '*', s)
    if 'anonymous' in s:
        s = re.sub(r'(?:\w+::)*\(anonymous namespace\)::', '', s)
    return s.replace('s3re::game::', '') if s.startswith(('s3re::game::', 'const s3re::game::')) else s


def casts(s):
    return len(re.findall(r'reinterpret_cast\s*<', s))


def split_top(s):
    out, depth, start = [], 0, 0
    for i, c in enumerate(s):
        if c in '(<[{':
            depth += 1
        elif c in ')>]}':
            depth -= 1
        elif c == ',' and depth == 0:
            out.append(s[start:i].strip())
            start = i + 1
    if s.strip():
        out.append(s[start:].strip())
    return out


def angle_end(s, i):
    depth = 0
    while i < len(s):
        if s[i] == '<':
            depth += 1
        elif s[i] == '>':
            depth -= 1
            if depth == 0:
                return i + 1
        elif s[i] == '(':
            d2 = 0
            while i < len(s):
                d2 += s[i] == '('
                d2 -= s[i] == ')'
                if d2 == 0:
                    break
                i += 1
        i += 1
    return -1


FILES = {}


def source(path):
    if path not in FILES:
        FILES[path] = open(path, 'rb').read().decode('latin1')
    return FILES[path]


HELPERS = {}


def forwarder(d):
    """(index of the address parameter, [param index | ('pack', index) | None], the
    function type's result type or None, helper parameter types) of a forwarding
    helper; None if d isn't one."""
    key = (str(d.location.file), d.location.offset)
    if key in HELPERS:
        return HELPERS[key]
    HELPERS[key] = None
    defn = d.get_definition() or d
    if defn.location.file is None:
        return None
    params = [x for x in defn.get_children() if x.kind == K.PARM_DECL]
    body = [x for x in defn.get_children() if x.kind == K.COMPOUND_STMT]
    if not body or not params:
        return None
    statements = list(body[0].get_children())
    whole = source(str(defn.location.file))
    # a local `using Fn = ...;` may come first
    if not statements or any(x.kind != K.DECL_STMT or not re.match(r'^(?:using|typedef)\b', whole[x.extent.start.offset:x.extent.end.offset])
                             for x in statements[:-1]):
        return None
    text = whole[statements[-1].extent.start.offset:body[0].extent.end.offset]
    m = re.match(r'^(return\s+)?reinterpret_cast\s*<', text)
    if not m:
        return None
    lt = m.end() - 1
    gt = angle_end(text, lt)
    if gt < 0:
        return None
    rest = text[gt:]
    m2 = re.match(r'^\(\s*(\w+)\s*\)\s*\(', rest)
    if not m2:
        return None
    names = [p.spelling for p in params]
    if m2[1] not in names:
        return None
    address = names.index(m2[1])
    open_ = m2.end() - 1
    depth, i = 0, open_
    while i < len(rest):
        depth += rest[i] == '('
        depth -= rest[i] == ')'
        if depth == 0:
            break
        i += 1
    if not re.match(r'^\s*;\s*\}$', rest[i + 1:]):
        return None
    mapping = []
    for piece in split_top(rest[open_ + 1:i]):
        if piece in ('nullptr', '0'):
            mapping.append(None)
            continue
        w = WRAPPER.match(piece)
        if not w or w[1] not in names or names.index(w[1]) == address:
            return None
        index = names.index(w[1])
        mapping.append(('pack', index) if w[2] else index)
    # the function type's result: the type of the call in the body
    result = None
    for node in statements[-1].walk_preorder():
        if node.kind == K.CALL_EXPR:
            result = node.type
            break
    used = bool(m[1])
    HELPERS[key] = (address, mapping, result if used else None, [p.type for p in params], used)
    return HELPERS[key]


def headercodes():
    codes = {}
    import glob
    for f in glob.glob(R + '/src/s3re/**/*.h', recursive=True):
        for m in re.finditer(r'(\w+) = S3RE_CODE\((\w+), ([\w:]+)\)', open(f, encoding='latin1').read()):
            codes.setdefault(m[1], set()).add((m[2], m[3]))
    return {k: next(iter(v)) for k, v in codes.items() if len(v) == 1}


def edits_of(p):
    chains.HELP.clear()
    HELPERS.clear()
    FILES.clear()
    try:
        u = parse(p)
    except Exception:
        return p, [], collections.Counter({'parse error': 1}), []
    f0 = R + '/' + p
    s = source(f0)
    out, why, log = [], collections.Counter(), []
    codes = dict((m[1], (m[2], m[3])) for m in re.finditer(r'(\w+) = S3RE_CODE\((\w+), ([\w:]+)\)', s))
    for k, v in HEADERCODES.items():
        codes.setdefault(k, v)
    fns = {}

    def collect(c):
        for d in c.get_children():
            if d.kind == K.FUNCTION_DECL:
                fns.setdefault(d.spelling, d)
            elif d.kind in (K.NAMESPACE, K.LINKAGE_SPEC):
                collect(d)
    collect(u.cursor)

    def txt(c):
        return s[c.extent.start.offset:c.extent.end.offset]

    def arg(a, pt, helper_type):
        core, t, n, h = peel(a)
        raw = txt(a)
        if not raw:
            return None
        x = txt(core)
        if helper_type is not None and size(helper_type) < 4 and canon(helper_type) != canon(pt):
            return None  # the helper narrowed the value
        if raw == 'nullptr':
            return raw if isptr(pt) else None
        if raw == '0' and isptr(pt):
            return 'nullptr'
        if canon(t) == canon(pt) or qual_ok(t, pt):
            return x
        if isptr(pt) and canon(t).kind in (T.CONSTANTARRAY,):
            if canon(t).element_type.get_canonical().spelling == re.sub('^const ', '', canon(pt).get_pointee().spelling):
                return x
            return None
        if isnum(pt) and isnum(t):
            if canon(pt).kind in (T.BOOL, T.ENUM) or canon(t).kind == T.ENUM:
                return None
            if size(t) > 4 or size(pt) > 4:
                return None
            if re.fullmatch(r'\d+u?|0x[0-9a-fA-F]+u?|k[A-Z]\w*', x):
                return x
            return f'static_cast<{spell(pt)}>({x})'
        if isptr(pt) and isptr(t):
            if drops_const(t, pt):
                return None
            if '(' in canon(pt).spelling.replace('(anonymous namespace)', ''):
                return None
            return f'{"static" if down_ok(t, pt) or canon(t).get_pointee().kind == T.VOID else "reinterpret"}_cast<{spell(pt)}>({x})'
        if isptr(pt) and isint(t) and '(' not in canon(pt).spelling.replace('(anonymous namespace)', ''):
            return f'reinterpret_cast<{spell(pt)}>({x})'
        if isint(pt) and isptr(t):
            return f'reinterpret_cast<{spell(pt)}>({x})'
        return None

    def visit(c, par):
        if c.kind == K.CALL_EXPR and c.location.file and str(c.location.file).replace('\\', '/') == f0:
            ref = c.referenced
            fw = forwarder(ref) if ref is not None and ref.kind in (K.FUNCTION_DECL, K.FUNCTION_TEMPLATE) else None
            ar = list(c.get_arguments())
            if fw and len(ar) > fw[0]:
                address, mapping, fnresult, helper_types, used = fw
                a, b = c.extent.start.offset, c.extent.end.offset
                at = ' '.join(txt(ar[address]).split())
                m = ADDRESS.match(at)
                addr = F = None
                if m:
                    addr, F = m[1], m[2]
                elif at.split('::')[-1] in codes:
                    addr, F = at, codes[at.split('::')[-1]][1]
                reason = None
                new = None
                if F is None:
                    reason = 'address is not a known function'
                else:
                    d = fns.get(F.split('::')[-1])
                    if d is not None and str(d.canonical.location.file).replace('\\', '/') == f0 and d.canonical.extent.start.offset > a:
                        d = None  # declared only after the call
                    if d is None:
                        reason = 'not declared'
                    else:
                        ps = list(d.type.argument_types())
                        pieces = []
                        for item in mapping:
                            if isinstance(item, tuple):
                                pieces += [(ar[k], None) for k in range(item[1], len(ar))]
                            elif item is None:
                                pieces.append(None)
                            elif item < len(ar):
                                pieces.append((ar[item], helper_types[item] if item < len(helper_types) else None))
                            else:
                                pieces = None
                                break
                        if pieces is None or len(pieces) != len(ps):
                            reason = 'argument count'
                        else:
                            xs = []
                            for piece, pt in zip(pieces, ps):
                                if piece is None:
                                    xs.append('nullptr' if isptr(pt) else None)
                                else:
                                    xs.append(arg(piece[0], pt, piece[1]))
                            if None in xs:
                                reason = 'argument type'
                            else:
                                rt, ct = d.result_type, c.type
                                call = f'S3RE_CALL({addr}, {F})(' + ', '.join(xs) + ')'
                                unused = par is not None and par.kind in (K.COMPOUND_STMT, K.IF_STMT, K.FOR_STMT) and s[b:b + 1] == ';'
                                if unused:
                                    new = call
                                elif canon(rt).kind == T.VOID:
                                    reason = 'result is void'
                                elif fnresult is None or canon(fnresult).kind == T.VOID:
                                    reason = 'result of the function type unknown'
                                elif canon(fnresult).kind not in (T.INVALID, T.UNEXPOSED, T.DEPENDENT) and size(rt) != size(fnresult):
                                    reason = 'result width'
                                elif canon(fnresult).kind in (T.INVALID, T.UNEXPOSED, T.DEPENDENT) and size(rt) != size(ct):
                                    reason = 'result width'
                                elif canon(rt) == canon(ct) or qual_ok(rt, ct):
                                    new = call
                                elif isnum(rt) and isnum(ct):
                                    if size(rt) >= size(ct) and canon(ct).kind != T.BOOL and canon(rt).kind != T.BOOL:
                                        new = f'static_cast<{spell(ct)}>({call})'
                                    else:
                                        reason = 'result width'
                                elif isptr(rt) and isptr(ct) and not drops_const(rt, ct):
                                    new = f'{"static" if down_ok(rt, ct) or canon(rt).get_pointee().kind == T.VOID else "reinterpret"}_cast<{spell(ct)}>({call})'
                                else:
                                    reason = 'result type'
                                if new and casts(new) > casts(s[a:b]):
                                    reason, new = 'more casts', None
                if new is not None:
                    out.append((a, b, new))
                    why['done'] += 1
                    log.append(f'{p}:{c.extent.start.line}: {new[:160]}')
                    return
                why[reason] += 1
                log.append(f'{p}:{c.extent.start.line}: [{reason}] {ref.spelling} {" ".join(s[a:b].split())[:140]}')
        for d in c.get_children():
            visit(d, c)

    for c in u.cursor.get_children():
        if str(c.location.file or '').replace('\\', '/') == f0:
            visit(c, None)
    return p, out, why, log


HEADERCODES = {}


def init():
    HEADERCODES.update(headercodes())


def main():
    paths = [a for a in sys.argv[1:] if not a.startswith('--')] or ['src/s3re']
    files = []
    for top in paths:
        listed = subprocess.run(['git', 'ls-files', top], capture_output=True, text=True, cwd=R).stdout.split()
        for f in listed:
            if f.endswith('.cpp') and idiomatic.area_of(f):
                text = open(R + '/' + f, encoding='utf-8', errors='replace').read()
                if not idiomatic.is_generated(text) and re.search(r'reinterpret_cast|CallAddress|S3RE_CODE', text):
                    files.append(f)
    total = collections.Counter()
    edited = 0
    with ProcessPoolExecutor(14, initializer=init) as ex:
        for p, es, why, log in ex.map(edits_of, files):
            total.update(why)
            if '--why' in sys.argv:
                for line in log:
                    print(line)
            if es and '--write' in sys.argv:
                s = open(R + '/' + p, 'rb').read().decode('latin1')
                for a, b, t in sorted(es, reverse=True):
                    s = s[:a] + t + s[b:]
                open(R + '/' + p, 'wb').write(s.encode('latin1'))
            edited += len(es)
    print(edited, 'edits;', total.most_common())


if __name__ == '__main__':
    main()
