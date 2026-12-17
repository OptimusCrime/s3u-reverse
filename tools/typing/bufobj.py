"""A byte/dword array (local or struct field) that the code only uses as one class C of its size
-> `C name`. bufobj.py [--write] [--why]"""
import os
import sys,re,collections,subprocess
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
from chains import canon,CASTS
from typecall import spell
def edits_of(p):
    try: u=parse(p)
    except Exception: return p,[],[]
    f0=R+'/'+p; s=open(f0,'rb').read().decode('latin1'); var={}; refs=collections.defaultdict(list)
    def here(c): return c.location.file and str(c.location.file).replace('\\','/')==f0
    def visit(c,par):
        if not here(c): return
        if c.kind in (K.VAR_DECL,K.FIELD_DECL):
            t=canon(c.type)
            if t.kind==T.CONSTANTARRAY and canon(t.element_type).spelling in('unsigned char','unsigned int') and t.get_size()>=8: var[(c.location.offset)]=c
        if c.kind in (K.DECL_REF_EXPR,K.MEMBER_REF_EXPR) and c.referenced is not None and c.referenced.location.offset in var and here(c.referenced):
            refs[c.referenced.location.offset].append((c,list(par)))
        for d in c.get_children(): visit(d,par+[c])
    for c in u.cursor.get_children(): visit(c,[])
    out=[]; log=[]
    for o,v in var.items():
        cls=set(); ok=True; es=[]; reason=''; size=canon(v.type).get_size()
        for c,par in refs[o]:
            i=len(par)-1
            while i>=0 and par[i].kind==K.UNEXPOSED_EXPR: i-=1
            q=par[i] if i>=0 else None; a,b=c.extent.start.offset,c.extent.end.offset
            if q is None: ok=False; break
            if q.kind==K.CXX_REINTERPRET_CAST_EXPR or q.kind==K.CXX_STATIC_CAST_EXPR:
                t=canon(q.type)
                if t.kind==T.POINTER and t.get_pointee().kind==T.RECORD:
                    d=t.get_pointee(); cls.add((re.sub('^const ','',spell(d)),d.get_size()))
                    x,y=q.extent.start.offset,q.extent.end.offset
                    if s[y:y+2]=='->': es.append((x,y+2,s[a:b]+'.'))
                    else: es.append((x,y,'&'+s[a:b]))
                elif t.kind in(T.UINT,T.ULONG) or t.kind==T.POINTER and canon(t.get_pointee()).kind==T.VOID: es.append((a,b,'&'+s[a:b]))
                else: ok=False; reason='cast to '+t.spelling
            elif q.kind==K.CALL_EXPR and any(x.extent.start.offset==a and x.extent.end.offset==b for x in q.get_arguments()):
                # an argument: fine when the parameter is void* or a class (Address(), Push(), ...)
                n=[x.extent.start.offset for x in q.get_arguments()].index(a); at=list(q.get_arguments())[n].type
                pt=canon(at)
                if pt.kind==T.POINTER and canon(pt.get_pointee()).kind==T.VOID: es.append((a,b,'&'+s[a:b]))
                else: ok=False; reason='argument '+s[q.extent.start.offset:b][:60]
            else: ok=False; reason=str(q.kind)[11:]+' '+re.sub(r'\s+',' ',s[q.extent.start.offset:q.extent.end.offset])[:70]
            if not ok: break
        if not cls: continue
        name=v.spelling
        if ok and len(cls)==1 and next(iter(cls))[1]==size:
            C=next(iter(cls))[0]; a,b=v.extent.start.offset,v.extent.end.offset
            x=s[a:b]; m=re.fullmatch(r'((?:alignas\(\d+\) )?)((?:static |const )*)std::uint(?:8|32)_t '+re.escape(name)+r'\[[^\]]*\](\s*=\s*\{\}|\{\})?',x)
            if not m or 'anonymous' in C: log.append((v.location.line,name,'declaration '+x[:60])); continue
            es.append((a,b,m[2]+C+' '+name+('{}' if m[3] else ''))); out+=es; log.append((v.location.line,name,'OK '+C))
        else: log.append((v.location.line,name,f'{reason or cls} size {size}'))
    return p,out,log
if __name__=='__main__':
    fs=[f for f in subprocess.run(['git','grep','-lE',r'std::uint(8|32)_t \w+\[','--','src/s3re'],capture_output=True,text=True,cwd=R).stdout.split() if f.endswith('.cpp')]
    n=0
    with ProcessPoolExecutor(14) as ex:
        for p,es,log in ex.map(edits_of,fs):
            for l in log:
                if l[2].startswith('OK'): n+=1
                if '--why' in sys.argv: print(p[14:],*l)
            s=open(R+'/'+p,'rb').read(); last=len(s)+1
            for a,b,t in sorted(set(es),reverse=True):
                if b>last: print('overlap',p,s[a:b][:80]); continue
                s=s[:a]+t.encode('latin1')+s[b:]; last=a
            if es and '--write' in sys.argv: open(R+'/'+p,'wb').write(s)
    print(n,'objects')
