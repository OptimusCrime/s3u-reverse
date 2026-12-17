"""Collapse cast chains that do nothing. usage: chains.py [--write] [files...]"""
import os
import sys,collections,json,re
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
CASTS={K.CXX_REINTERPRET_CAST_EXPR,K.CXX_STATIC_CAST_EXPR,K.CXX_FUNCTIONAL_CAST_EXPR}
PTR=T.POINTER
def canon(t): return t.get_canonical()
def isptr(t): return canon(t).kind==PTR
def isfn(t): 
    c=canon(t)
    return c.kind==PTR and c.get_pointee().kind in (T.FUNCTIONPROTO,T.FUNCTIONNOPROTO)
def isint(t): return canon(t).kind in (T.UINT,T.INT,T.ULONG,T.LONG)
def ok(t): return (isptr(t) and not isfn(t)) or isint(t)
def kids(c): return [x for x in c.get_children() if x.kind.is_expression()]
HELP={}
def helper(fd):
    """a function that only casts its one argument"""
    k=(str(fd.location.file),fd.location.offset)
    if k in HELP: return HELP[k]
    HELP[k]=False
    d=fd.get_definition()
    if d is None or d.kind!=K.FUNCTION_DECL: return False
    ps=list(d.get_arguments())
    if len(ps)!=1 or not ok(ps[0].type) or not ok(d.result_type): return False
    b=[x for x in d.get_children() if x.kind==K.COMPOUND_STMT]
    if not b: return False
    st=list(b[0].get_children())
    if len(st)!=1 or st[0].kind!=K.RETURN_STMT: return False
    e=kids(st[0])
    if len(e)!=1: return False
    core,t,n,_=peel(e[0])
    r=core.kind==K.DECL_REF_EXPR and core.referenced==ps[0] and n>0
    HELP[k]=r
    return r
TXT={}
def refcast(c):
    f=str(c.location.file)
    if f not in TXT: TXT[f]=open(f,'rb').read()
    s=TXT[f][c.extent.start.offset:c.extent.start.offset+300]
    i=s.find(b'>(')
    return i>0 and s[:i].rstrip().endswith(b'&')
def drops_const(frm,to):
    f,t=canon(frm),canon(to)
    return f.kind==PTR and t.kind==PTR and f.get_pointee().is_const_qualified() and not t.get_pointee().is_const_qualified()
def record(t):
    c=canon(t)
    if c.kind!=PTR: return None
    p=c.get_pointee()
    return p.get_declaration() if p.kind==T.RECORD else None
def peel(c):
    """(core expression, its value type, reinterpret_casts and helpers removed, any helper)"""
    n=0;h=False
    t=c.type
    while True:
        if c.kind in CASTS and ok(c.type) and not refcast(c):
            e=kids(c)
            if len(e)!=1: break
            i=e[0]; it=i.type
            if canon(it).kind in (T.CONSTANTARRAY,T.INCOMPLETEARRAY): break
            if not ok(it): break
            # static_cast between different classes may move the pointer
            if c.kind!=K.CXX_REINTERPRET_CAST_EXPR and isptr(it) and isptr(c.type):
                a,b=record(it),record(c.type)
                if a and b and a!=b: break
            if c.kind==K.CXX_REINTERPRET_CAST_EXPR: n+=1
            c=i;t=it;continue
        if c.kind==K.PAREN_EXPR:
            e=kids(c)
            if len(e)!=1: break
            c=e[0];t=c.type;continue
        if c.kind==K.UNEXPOSED_EXPR:
            e=kids(c)
            if len(e)!=1: break
            i=e[0]
            if not ok(i.type) or not ok(c.type): break
            if isptr(i.type)!=isptr(c.type): break
            a,b=record(i.type),record(c.type)
            if a and b and a!=b: break
            if i.kind==K.CALL_EXPR and i.type.get_declaration().kind==K.CLASS_DECL: break
            c=i;t=i.type;continue
        if c.kind==K.CALL_EXPR and c.referenced is not None and c.referenced.kind==K.FUNCTION_DECL and helper(c.referenced):
            a=list(c.get_arguments())
            if len(a)!=1 : break
            # the argument may be implicitly converted from another type
            n+=1;h=True;c=a[0];t=c.type;continue
        break
    return c,t,n,h
SIMPLE={K.DECL_REF_EXPR,K.MEMBER_REF_EXPR,K.CALL_EXPR,K.ARRAY_SUBSCRIPT_EXPR,K.PAREN_EXPR,K.CXX_THIS_EXPR}|CASTS
def decay(t):
    c=canon(t)
    return c
def ptr_same(a,b): return canon(a)==canon(b)
def derives(d,b):
    """b is a base class of d at its start"""
    d=d.get_definition() if d else None
    while d is not None:
        bs=[x for x in d.get_children() if x.kind==K.CXX_BASE_SPECIFIER]
        if len(bs)!=1: return False
        n=canon(bs[0].type).get_declaration()
        if n.canonical==b.canonical: return True
        d=n.get_definition()
    return False
def qual_ok(frm,to):
    """implicit pointer conversion frm -> to without a change of address"""
    f,t=canon(frm),canon(to)
    if f==t: return True
    if f.kind!=PTR or t.kind!=PTR: return False
    fp,tp=f.get_pointee(),t.get_pointee()
    if fp.is_const_qualified() and not tp.is_const_qualified(): return False
    if fp.is_volatile_qualified() and not tp.is_volatile_qualified(): return False
    if tp.kind==T.VOID: return fp.kind!=T.FUNCTIONPROTO
    u=lambda x:x.spelling.replace('const ','',1) if x.kind!=PTR else None
    if fp.kind==T.RECORD and tp.kind==T.RECORD and derives(fp.get_declaration(),tp.get_declaration()): return True
    return u(fp) is not None and u(fp)==u(tp)
def shadowed(frm,to):
    """(base name, members the classes below it declare too)"""
    f,t=canon(frm),canon(to)
    if f.kind!=PTR or t.kind!=PTR: return None
    d,b=f.get_pointee().get_declaration(),t.get_pointee().get_declaration()
    if f.get_pointee().kind!=T.RECORD or t.get_pointee().kind!=T.RECORD or d.canonical==b.canonical: return None
    names=set(); d=d.get_definition()
    while d is not None and d.canonical!=b.canonical:
        names|={x.spelling for x in d.get_children()}
        bs=[x for x in d.get_children() if x.kind==K.CXX_BASE_SPECIFIER]
        d=canon(bs[0].type).get_declaration().get_definition() if bs else None
    return b.spelling,names
def down_ok(frm,to):
    f,t=canon(frm),canon(to)
    if f.kind!=PTR or t.kind!=PTR: return False
    fp,tp=f.get_pointee(),t.get_pointee()
    if fp.is_const_qualified() and not tp.is_const_qualified(): return False
    return fp.kind==T.RECORD and tp.kind==T.RECORD and derives(tp.get_declaration(),fp.get_declaration())
def edits_of(p):
    HELP.clear(); u=parse(p); src={}; out=collections.defaultdict(list); stats=collections.Counter()
    def text(f):
        if f not in src: src[f]=open(f,'rb').read()
        return src[f]
    def ext(c): return c.extent.start.offset,c.extent.end.offset
    def visit(c,parent):
        if (c.kind in CASTS or c.kind==K.CALL_EXPR) and ok(c.type):
            core,t,n,h=peel(c)
            if n and core!=c and c.location.file:
                f=str(c.location.file).replace('\\','/')
                a,b=ext(c);x,y=ext(core);s=text(f)
                head=s[a:a+20]
                good=a<x and y<=b and s[b-1:b]==b')' and (head.startswith((b'reinterpret_cast<',b'static_cast<')) or c.kind==K.CALL_EXPR)
                if good and s[a:x].count(b'(')>=1 and b'S3RE_' not in s[a:x]:
                    to=c.type; body=s[x:y]; new=None
                    nr=s[a:x].count(b'reinterpret_cast<')+ (1 if h else 0)
                    ct=canon(t)
                    if ct.kind in (T.CONSTANTARRAY,): pass
                    if qual_ok(t,to): new=body; left=0
                    elif isint(to) and isint(t): new=b'static_cast<'+to.spelling.encode()+b'>('+body+b')'; left=0
                    elif nr>=1 and c.kind!=K.CALL_EXPR and down_ok(t,to): new=b'static_cast<'+to.spelling.encode()+b'>('+body+b')'; left=0
                    elif nr>1 and not drops_const(t,to):
                        new=b'reinterpret_cast<'+to.spelling.encode()+b'>('+body+b')'; left=1
                        if h and c.kind==K.CALL_EXPR and c.referenced and head[:17]!=b'reinterpret_cast<': new=None
                    if new is not None and b'(anonymous' in new: new=None
                    if new is body: shadow=shadowed(t,to)
                    else: shadow=None
                    if new is not None and new is body:
                        q,r=a,b
                        simple=core.kind in SIMPLE and body[:1]!=b'&'
                        if body[:1]==b'&' and core.kind==K.CALL_EXPR and s[r:r+2]==b'->': simple=True;new=body=body[1:]
                        # (x)->  becomes x->
                        while simple and s[q-1:q]==b'(' and s[r:r+1]==b')' and not (s[q-2:q-1].isalnum() or s[q-2:q-1] in b'_>)]'): q-=1;r+=1
                        after=s[r:r+2].lstrip()
                        if not simple:
                            if after[:1] in (b'-',b'.',b'[') and s[r:r+2]==b'->' and body[:1]==b'&' and core.kind==K.UNARY_OPERATOR and kids(core) and kids(core)[0].kind in SIMPLE:
                                new=body[1:].strip()+b'.'; r+=2
                            elif not(s[q-1:q]==b'(' and s[r:r+1]==b')') and not (s[q-1:q] in b'(, ' and s[r:r+1] in b',);' ): new=b'('+body+b')'
                        a,b=q,r
                        if shadow:
                            m=re.match(rb'\s*->\s*(\w+)',s[b:b+100])
                            if not m and new.endswith(b'.'): m=re.match(rb'()',b''); m=re.match(rb'\s*(\w+)',s[b:b+100])
                            if m and m[1].decode() in shadow[1]:
                                new=new+s[b:b+m.start(1)]+shadow[0].encode()+b'::'; b=b+m.start(1)
                    if new is not None:
                        out[f].append((a,b,new.decode(),c.extent.start.line)); stats[(n,left if new else 0)]+=1
                        # inner chains are found in the next round
                        return
        for d in c.get_children(): visit(d,c)
    import idiomatic
    for c in u.cursor.get_children():
        f=str(c.location.file or '').replace('\\','/')
        if not f.startswith(R+'/src/s3re/'): continue
        if f.endswith('.h') and '_methods.h' in f: continue
        visit(c,None)
    return p,{k:sorted(set(v)) for k,v in out.items()}
def main():
    import idiomatic
    gen={p for p,r in idiomatic.working_tree({}).items() if r['generated']}
    files=[a for a in sys.argv[1:] if a!='--write'] or [p for p in idiomatic.working_tree({}) if p.endswith('.cpp') and p not in gen]
    allv=collections.defaultdict(set)
    with ProcessPoolExecutor(12) as ex:
        for p,o in ex.map(edits_of,files):
            for f,v in o.items(): allv[f].update(v)
    total=0
    for f,v in sorted(allv.items()):
        rel=f[len(R)+1:]
        if rel in gen: continue
        s=open(f,'rb').read(); last=len(s)+1; 
        for a,b,new,line in sorted(v,reverse=True):
            if b>last: continue
            if '--write' not in sys.argv and total%17==0: print(f"{rel[14:]}:{line}\n   - {s[a-12:b+14].decode(errors='replace')!r}\n   + {new!r}")
            total+=1; s=s[:a]+new.encode()+s[b:]; last=a
        if '--write' in sys.argv: open(f,'wb').write(s)
    print(total,'edits in',len(allv),'files')
if __name__=='__main__': main()
