"""Turn a first member that is the base class into a real base. inherit.py [--write]"""
import os
import sys,collections,re,subprocess
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
import ctypes
PAIRS={'RequestNote':'base','HouseRequestNote':'request','HouseGroundRequestNote':'request','CDirectInputException':'base','CDIMouse':'base',
'CMemorySoundFile':'base','CDirectSoundException':'base','CFileMapping':'handle','CAssertmentFailed':'base','CHResult':'base','CCodeException':'base',
'CSurface':'simple','COffscreenSurface':'surface','CGameDrawer':'draw','CLandscapeSurface':'surface','CSoundEffectBuffer':'base','CGameNetSession':'play',
'CStructuredException':'base','CEvent':'waitable','CThread':'waitable','CFTPSession':'base','CFileNotFound':'base','CSoundData':'base','NetSession':'game'}
def spell(loc):
    f=ctypes.c_void_p();l=ctypes.c_uint();c=ctypes.c_uint();o=ctypes.c_uint()
    fn=cindex.conf.lib.clang_getSpellingLocation
    fo=cindex.c_object_p()
    fn(loc,ctypes.byref(fo),ctypes.byref(l),ctypes.byref(c),ctypes.byref(o))
    return o.value
try:
    cindex.conf.lib.clang_getSpellingLocation.argtypes=[cindex.SourceLocation,ctypes.POINTER(cindex.c_object_p),ctypes.POINTER(ctypes.c_uint),ctypes.POINTER(ctypes.c_uint),ctypes.POINTER(ctypes.c_uint)]
    cindex.conf.lib.clang_getSpellingLocation.restype=None
except Exception as e: print(e)
SRC={}
def text(f):
    if f not in SRC: SRC[f]=open(f,'rb').read()
    return SRC[f]
def owner(d):
    return d.semantic_parent.spelling if d is not None and d.kind==K.FIELD_DECL else None
def members(t): return {x.spelling for x in t.get_children() if x.spelling}
def edits_of(a):
    p,tests=a
    try: u=parse(p,tests)
    except Exception: return {}
    out=collections.defaultdict(set)
    def visit(c,par):
        r=c.referenced if c.kind==K.MEMBER_REF_EXPR else None
        if r is not None and owner(r) in PAIRS and PAIRS[owner(r)]==r.spelling and c.location.file:
            f=str(c.location.file).replace('\\','/')
            if f.startswith(R+'/src/s3re/'):
                s=text(f); F=r.spelling.encode(); o=spell(c.location)
                if s[o:o+len(F)]!=F: out[f].add((-1,-1,f'? line {c.location.line}'))
                else:
                    base=r.type.spelling; D=r.semantic_parent
                    e=o+len(F); m=re.match(rb'\s*\.\s*(\w+)',s[e:e+120])
                    k=re.search(rb'(->|\.)\s*$',s[:o][-40:])
                    if m:
                        x=m[1].decode()
                        hid=x in members(D)-{r.spelling}
                        out[f].add((o,e+m.start(1),(base.split('::')[-1]+'::') if hid else ''))
                    elif k is None: # implicit this
                        amp=s[o-1:o]==b'&'
                        out[f].add((o-1 if amp else o,e,'this' if amp else f'static_cast<{base}&>(*this)'))
                    else:
                        kids=[x for x in c.get_children()]
                        st=kids[0] if kids else None
                        a0=spell(st.extent.start) if st else None
                        op=o-len(k[0]); E=s[a0:op].decode(); arrow=k[1]==b'->'
                        amp=s[a0-1:a0]==b'&' and s[a0-2:a0-1]!=b'&'
                        if len(E)>200 or not E: out[f].add((-1,-1,f'? line {c.location.line}'))
                        elif amp: out[f].add((a0-1,e,E if arrow else '&'+E))
                        else: out[f].add((a0,e,f'static_cast<{base}&>({"*" if arrow else ""}{E})'))
        for d in c.get_children(): visit(d,c)
    for c in u.cursor.get_children():
        f=str(c.location.file or '').replace('\\','/')
        if f.startswith(R+'/src/s3re/'): visit(c,None)
    return dict(out)
if __name__=='__main__':
    fs=[f for f in subprocess.run(['git','ls-files','src/s3re'],capture_output=True,text=True,cwd=R).stdout.split() if f.endswith('.cpp')]
    allE=collections.defaultdict(set)
    with ProcessPoolExecutor(14) as ex:
        for r in ex.map(edits_of,[(f,t) for f in fs for t in (False,True)],chunksize=8):
            for f,e in r.items(): allE[f]|=e
    n=0
    for f,es in allE.items():
        s=text(f); done=[]
        for a,b,t in sorted(es,key=lambda e:(-e[0],e[1])):
            if a<0: print('skip',f[len(R)+10:],t); continue
            if done and b>done[-1][0]: print('overlap',f[len(R)+10:],s[:a].count(b'\n')+1,t); continue
            done.append((a,b)); s=s[:a]+t.encode()+s[b:]; n+=1
        SRC[f]=s
    for f in [R+'/'+x for x in subprocess.run(['git','ls-files','src/s3re'],capture_output=True,text=True,cwd=R).stdout.split() if x.endswith(('.h','.cpp'))]:
        s=text(f).decode('utf8'); o=s
        for D,F in PAIRS.items():
            def decl(m): return f'struct {D} : {m[2]} {{\n'+(m[1] or '')
            s=re.sub(r'^struct '+D+r' \{\n((?:\s*//[^\n]*\n)*)\s+((?:\w+::)*\w+) '+F+r';[^\n]*\n',decl,s,flags=re.M)
            s=re.sub(r'offsetof\(((?:\w+::)*'+D+r'), '+F+r'\.',r'offsetof(\1, ',s)
        SRC[f]=s.encode('utf8')
        if s!=o: n+=1
    print(n,'edits')
    if '--write' in sys.argv:
        for f,s in SRC.items():
            if s!=open(f,'rb').read(): open(f,'wb').write(s)
