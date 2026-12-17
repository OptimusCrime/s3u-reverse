"""S3RE_CALL(a, F)(object, nullptr, args) -> object->Method(args), for the functions the generated
class methods have (tools/class_methods.py). tomethod.py [--write]"""
import os
import sys,re,collections,subprocess,pathlib
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
from chains import canon,SIMPLE
import class_methods as cm
CALL=re.compile(r'S3RE_CALL\(([\w:]+),\s*([\w:]+)\)\s*\(')
def table():
    src=cm.registrations(); M={}
    for c in cm.CLASSES:
        for r in cm.methods(c,src)[0]: M[r[1].split('::')[-1]]=(c.name.split('::')[-1],r[0])
    return M
M=None
def init():
    global M; M=table()
def edits_of(p):
    try: u=parse(p)
    except Exception: return p,[],{}
    f0=R+'/'+p; s=open(f0,'rb').read().decode('latin1'); out=[]; why=collections.Counter()
    def txt(c): return s[c.extent.start.offset:c.extent.end.offset]
    def visit(c,own):
        if c.kind in (K.FUNCTION_DECL,K.CXX_METHOD): own=c.spelling
        if c.kind==K.CALL_EXPR and c.location.file and str(c.location.file).replace('\\','/')==f0:
            a,b=c.extent.start.offset,c.extent.end.offset; m=CALL.match(s,a); ar=list(c.get_arguments())
            if m and ar:
                F=m[2].split('::')[-1]; r=M.get(F)
                if r is None: why['no method']+=1
                else:
                    t=canon(ar[0].type); x=txt(ar[0])
                    ok=t.kind==T.POINTER and not t.get_pointee().is_const_qualified() and t.get_pointee().get_declaration().spelling==r[0]
                    if not ok: why['other class']+=1
                    elif len(ar)>1 and txt(ar[1])!='nullptr': why['EDX']+=1
                    elif x.startswith('S3RE') or not x: why['macro']+=1
                    else:
                        # `&` and simple expressions need no parentheses
                        core=ar[0]
                        while core.kind==K.UNEXPOSED_EXPR and len(list(core.get_children()))==1: core=list(core.get_children())[0]
                        if x.startswith('&') and re.fullmatch(r'&[\w.:\[\]>-]+(?:\(\))?',x): q=x[1:]+'.'
                        elif core.kind in SIMPLE or re.fullmatch(r'[\w.:>-]+(\([\w., &:>-]*\))?',x): q=x+'->'
                        else: q='('+x+')->'
                        start=ar[2].extent.start.offset if len(ar)>2 else None
                        end=s.rindex(')',a,b)
                        out.append((a,b,q+r[1]+'('+(s[start:end] if start else '')+')')); why['done']+=1; return
        for d in c.get_children(): visit(d,own)
    for c in u.cursor.get_children():
        if str(c.location.file or '').replace('\\','/')==f0: visit(c,None)
    return p,out,why
if __name__=='__main__':
    fs=[f for f in subprocess.run(['git','grep','-lE',r'S3RE_CALL\(','--','src/s3re'],capture_output=True,text=True,cwd=R).stdout.split() if f.endswith('.cpp') and '/msvc6/static' not in f and 'deleting_destructors' not in f and '_tables' not in f]
    tot=collections.Counter(); n=0
    with ProcessPoolExecutor(14,initializer=init) as ex:
        for p,es,w in ex.map(edits_of,fs):
            tot.update(w); s=open(R+'/'+p,'rb').read()
            for a,b,t in sorted(es,reverse=True):
                if '--show' in sys.argv and n%6==0: print(p[14:],re.sub(r'\s+',' ',s[a:b].decode('latin1'))[:130],'\n      ',t[:150])
                s=s[:a]+t.encode('latin1')+s[b:]; n+=1
            if es and '--write' in sys.argv: open(R+'/'+p,'wb').write(s)
    print(n,tot.most_common())
