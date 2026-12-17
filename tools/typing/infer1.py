"""Extract the value flows of the whole program (clang, per file) -> flows.pkl
node: declaration that holds a 32-bit value: ('P',usr,i) parameter, ('R',usr) result, ('F',usr) field, ('V',usr) variable
site: (file,A,B,a,b,core,coretype,dest,desttype,ncasts,simple,lit,ctx)  text [A,B) is the whole cast chain, [a,b) the core"""
import os
import sys,pickle,re,collections,time
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from chains import *
FL=F+['/DS3RE_WITH_TESTS=1','/DS3RE_DIRECT_CALLS=1']
PRE=R+'/src/s3re/'
E=K.UNEXPOSED_EXPR
def path(c): return str(c.location.file or '').replace('\\','/')
def cs(t): return t.get_canonical().spelling
def ty(t):
    """canonical spelling of a scalar 32-bit type we handle, else None"""
    c=t.get_canonical()
    if c.kind==PTR:
        p=c.get_pointee()
        if p.kind in (T.FUNCTIONPROTO,T.FUNCTIONNOPROTO): return 'fn'
        return c.spelling.replace(' const','') if c.is_const_qualified() else c.spelling
    if c.kind in (T.UINT,T.INT,T.ULONG,T.LONG): return 'int'
    if c.kind==T.BOOL: return 'bool'
    if c.kind==T.VOID: return 'void'
    return None
TYPETXT=re.compile(r'^((?:(?:static|inline|constexpr|const|extern|virtual|__forceinline|\[\[nodiscard\]\]|\[\[maybe_unused\]\])\s+)*)((?:std::)?u?int(?:32|ptr)_t|(?:const )?void\s*\*|(?:const )?std::uint8_t\s*\*|auto\*?|(?:const )?[\w:]+\s*\*)\s*(const\s+)?$')
def conf_template(f):
    t=cindex.conf.lib.clang_getSpecializedCursorTemplate(f)
    return t is not None and t.kind!=K.INVALID_FILE if hasattr(K,'INVALID_FILE') else t is not None
class TU:
    def __init__(s,p):
        s.p=p; s.u=cindex.Index.create().parse(R+'/'+p,args=FL); s.txt={}; s.sites=set(); s.decls={}; s.frozen=collections.Counter(); s.byname={}; s.equal=set(); s.bases={}; s.scopes={}
    def text(s,f):
        if f not in s.txt: s.txt[f]=open(f,'rb').read()
        return s.txt[f]
    def rng(s,c): return c.extent.start.offset,c.extent.end.offset
    def fkey(s,fd):
        k=fd.get_usr(); return k
    def node(s,d):
        if d is None: return None
        if d.kind==K.PARM_DECL:
            q=d.semantic_parent
            if q is None or q.kind not in (K.FUNCTION_DECL,K.CXX_METHOD): return None
            a=list(q.get_arguments())
            for i,x in enumerate(a):
                if x==d: return ('P',s.fkey(q),i)
            return None
        if d.kind==K.VAR_DECL: return ('V',d.get_usr()or f'{path(d)}:{d.location.offset}')
        if d.kind==K.FIELD_DECL: return ('F',d.get_usr())
        if d.kind in (K.FUNCTION_DECL,K.CXX_METHOD): return ('R',s.fkey(d))
        return None
    def freeze(s,n,why):
        if n: s.frozen[(n,why)]+=1
    def decl(s,d,n,tp,start,end):
        """where the type of node n is written"""
        f=path(d)
        t=ty(tp)
        if t is None or t in('bool','void','fn'): return
        if not f.startswith(PRE): s.freeze(n,'outside'); return
        raw=s.text(f)[start:end]
        try: m=TYPETXT.match(raw.decode())
        except UnicodeDecodeError: m=None
        sc=[];q=d.semantic_parent
        while q is not None and q.kind!=K.TRANSLATION_UNIT:
            sc.append(q.spelling); q=q.semantic_parent
        s.decls.setdefault(n,set()).add((f,start+len(m[1].encode()) if m else start,end,m[2] if m else None,t,'::'.join(reversed(sc)),d.spelling, d.lexical_parent.kind.name if d.lexical_parent is not None else ''))
    def fnhead(s,fd):
        """type text of a function's result: up to the calling convention or name"""
        f=path(fd); a=fd.extent.start.offset; b=fd.location.offset
        raw=s.text(f)[a:b]
        m=re.match(rb'.*?(?=\b__fastcall\b|\b__stdcall\b|\b__cdecl\b|\b__thiscall\b|$)',raw,re.S)
        e=a+m.end(); t=s.text(f)
        # a qualified name (Class::Method): the name begins earlier
        x=t[a:e].decode(errors='replace')
        x2=re.sub(r'[\w:]+::$','',x); e=a+len(x2.encode())
        return a,e
    # ------------------------------------------------ expressions
    def core(s,c):
        """peel explicit and implicit casts from an expression: (core, its type, reinterpret_casts)"""
        n=0
        while True:
            if c.kind in CASTS and not refcast(c):
                e=kids(c)
                if len(e)!=1 or ty(c.type) in(None,'fn','bool','void') or ty(e[0].type) in (None,'fn','bool','void'): break
                if c.kind!=K.CXX_REINTERPRET_CAST_EXPR:
                    a,b=record(e[0].type),record(c.type)
                    if a and b and a!=b: break
                else: n+=1
                c=e[0]; continue
            if c.kind in (E,K.PAREN_EXPR):
                e=kids(c)
                if len(e)!=1 or ty(e[0].type) is None or ty(c.type) is None: break
                if c.kind==E and ty(c.type)!=ty(e[0].type) and (ty(c.type) in('bool','fn') or (ty(e[0].type)=='int')!=(ty(c.type)=='int')): break
                if c.kind==E:
                    a,b=record(e[0].type),record(c.type)
                    if a and b and a!=b: break
                c=e[0]; continue
            break
        return c,n
    def callee(s,c):
        """the function a call goes to, also through Original_X and decltype(&X) pointers"""
        r=c.referenced
        if r is not None and r.kind in (K.FUNCTION_DECL,K.CXX_METHOD): return r
        if r is not None:
            m=re.search(r'decltype\(&?([\w:]+)\)',r.type.spelling)
            if not m and r.kind==K.VAR_DECL and r.spelling.startswith('Original_'): m=re.match(r'Original_(\w+)',r.spelling)
            if m: return s.byname.get(m[1].split('::')[-1])
        e=next(iter(c.get_children()),None)
        while e is not None and e.kind in (K.PAREN_EXPR,E,K.UNARY_OPERATOR): e=next(iter(e.get_children()),None)
        if e is not None and e.kind==K.DECL_REF_EXPR and e.referenced is not None and e.referenced.kind in(K.FUNCTION_DECL,K.CXX_METHOD):
            s.callees.add((path(e),e.extent.start.offset)); return e.referenced
        return None
    def value_node(s,c):
        if c.kind in (K.DECL_REF_EXPR,K.MEMBER_REF_EXPR): 
            r=c.referenced
            return s.node(r) if r is not None and r.kind in (K.PARM_DECL,K.VAR_DECL,K.FIELD_DECL) else None
        if c.kind==K.CALL_EXPR:
            f=s.callee(c)
            return ('R',s.fkey(f)) if f is not None else None
        return None
    def site(s,expr,dest,dt,ctx):
        """the value of `expr` goes to node dest (or to something of type dt)"""
        f=path(expr)
        if not f.startswith(PRE): return
        co,n=s.core(expr)
        A,B=s.rng(expr); a,b=s.rng(co)
        # implicit wrappers have the same extent
        if not(A<=a and b<=B): return
        cn=s.value_node(co); ct=ty(co.type)
        if co.type.get_canonical().kind in (T.CONSTANTARRAY,T.INCOMPLETEARRAY): 
            ct=co.type.get_canonical().element_type.spelling+' *'
        tx=s.text(f)[a:b]
        lit=co.kind in (K.INTEGER_LITERAL,K.CXX_NULL_PTR_LITERAL_EXPR) and tx.lower().rstrip(b'ul') in (b'0',b'nullptr',b'0x0')
        if b<=a: return
        ok_=tx[:1]!=b'#'
        s.sites.add((f,A,B,a,b,cn,ct,dest,dt,n,co.kind in SIMPLE and tx[:1]!=b'&',lit,ctx))
        s.done.add((f,a,b))
    def asis(s,c,ctx):
        """a node used in a context that expects its present type"""
        n=s.value_node(c)
        if n: s.site(c,None,ty(c.type),ctx)
    def fnflow(s,x,t):
        """a function used as a value of type t: fine when t is taken from a function"""
        while x.kind in (K.PAREN_EXPR,E) and len(kids(x))==1 or x.kind==K.UNARY_OPERATOR and kids(x): x=kids(x)[0]
        if x.kind!=K.DECL_REF_EXPR or x.referenced is None or x.referenced.kind!=K.FUNCTION_DECL: return
        for _ in range(5):
            if 'decltype' in t.spelling: 
                m=re.search(r'decltype\(&?([\w:]+)\)',t.spelling)
                if m and m[1].split('::')[-1]==x.referenced.spelling: return
                if m:
                    o=s.byname.get(m[1].split('::')[-1]); s.refsites.add((s.fkey(x.referenced),'same as '+(s.fkey(o) if o is not None else '?'),0,'')); return
            d=t.get_declaration()
            if d.kind not in (K.TYPEDEF_DECL,K.TYPE_ALIAS_DECL): break
            t=d.underlying_typedef_type
        s.refsites.add((s.fkey(x.referenced),'hand '+path(x).replace(PRE,''),x.extent.start.offset,''))
    def args(s,c):
        e0=next(iter(c.get_children()),None)
        while e0 is not None and e0.kind in (K.PAREN_EXPR,E,K.UNARY_OPERATOR): e0=next(iter(e0.get_children()),None)
        if e0 is not None: s.callees.add((path(e0),e0.extent.start.offset))
        f=s.callee(c); al=list(c.get_arguments())
        if f is not None:
            ps=list(f.get_arguments())
            for i,x in enumerate(al):
                if x is None: continue
                if i<len(ps) and ty(ps[i].type)=='fn' and not conf_template(f): s.fnflow(x,ps[i].type)
                if i<len(ps) and ps[i].type.get_canonical().kind!=T.LVALUEREFERENCE:
                    s.site(x,('P',s.fkey(f),i),ty(ps[i].type),'arg')
            return
        r=c.referenced
        # through a function pointer type
        e=[x for x in c.get_children()]
        t=e[0].type.get_canonical() if e else None
        if t is not None and t.kind==PTR: t=t.get_pointee()
        if t is not None and t.kind==T.FUNCTIONPROTO:
            for x,pt in zip(al,list(t.argument_types())):
                if x is not None and ty(pt)=='fn': s.fnflow(x,pt)
                if x is not None and pt.get_canonical().kind!=T.LVALUEREFERENCE: s.site(x,None,ty(pt),'fparg')
    def walk(s,c,parent,fn):
        k=c.kind
        if k in (K.FUNCTION_DECL,K.CXX_METHOD) : 
            s.function(c); fn=c
        elif k==K.FUNCTION_TEMPLATE or k==K.CLASS_TEMPLATE: s.tmpl+=1; [s.walk(x,c,c) for x in c.get_children()]; s.tmpl-=1; return
        elif k==K.VAR_DECL:
            n=s.node(c)
            if path(c).startswith(PRE): 
                s.decl(c,n,c.type,c.extent.start.offset,c.location.offset)
            if s.tmpl: s.freeze(n,'template')
            e=kids(c)
            if e and ty(c.type)=='fn': s.fnflow(e[-1],c.type)
            if e and c.type.get_canonical().kind not in(T.LVALUEREFERENCE,) and ty(c.type): s.site(e[-1],n,ty(c.type),'init')
            elif e and c.type.get_canonical().kind==T.LVALUEREFERENCE: s.addr(e[-1],'ref')
        elif k==K.FIELD_DECL:
            s.decl(c,s.node(c),c.type,c.extent.start.offset,c.location.offset)
            if c.is_bitfield(): s.freeze(s.node(c),'bits')
        elif k in (K.STRUCT_DECL,K.CLASS_DECL) and c.is_definition():
            b=[x for x in c.get_children() if x.kind==K.CXX_BASE_SPECIFIER]
            if b: s.bases[c.type.get_canonical().spelling]=b[0].type.get_canonical().spelling
        elif k==K.RETURN_STMT:
            e=kids(c)
            if e and fn is not None and fn.kind in (K.FUNCTION_DECL,K.CXX_METHOD): 
                rt=ty(fn.result_type)
                if rt and fn.result_type.get_canonical().kind!=T.LVALUEREFERENCE: s.site(e[0],('R',s.fkey(fn)),rt,'ret')
        elif k==K.CALL_EXPR:
            s.args(c)
        elif k in (K.BINARY_OPERATOR,):
            e=kids(c)
            if len(e)==2:
                op=c.spelling or ''
                if not op:
                    t=s.text(path(c))[e[0].extent.end.offset:e[1].extent.start.offset].decode(errors='replace') if path(c).startswith(PRE) else ''
                    op=t.strip()
                if op=='=':
                    if ty(e[0].type)=='fn': s.fnflow(e[1],e[0].type)
                    n=s.value_node(e[0]) if e[0].kind in(K.DECL_REF_EXPR,K.MEMBER_REF_EXPR) else None
                    if e[0].kind==K.PAREN_EXPR: s.asis(e[0],'lhs')
                    if ty(e[0].type): s.site(e[1],n,ty(e[0].type),'assign')
                    if n: s.done.add((path(e[0]),)+s.rng(e[0])); 
                    if c.type.kind and parent is not None and parent.kind not in (K.COMPOUND_STMT,K.IF_STMT,K.FOR_STMT,K.WHILE_STMT,K.PAREN_EXPR,K.CASE_STMT,K.DEFAULT_STMT): s.freeze(n,'chained =')
                elif op in ('==','!='):
                    l,_=s.core(e[0]); r,_=s.core(e[1])
                    ln=s.value_node(l); rn=s.value_node(r)
                    z=lambda q:q.kind in(K.INTEGER_LITERAL,K.CXX_NULL_PTR_LITERAL_EXPR) and s.text(path(q))[q.extent.start.offset:q.extent.end.offset].lower().rstrip(b'ul') in (b'0',b'nullptr')
                    if path(c).startswith(PRE):
                        if z(r) and ln and l.extent.start.offset==e[0].extent.start.offset: s.done.add((path(l),)+s.rng(l))
                        elif z(l) and rn and r.extent.start.offset==e[1].extent.start.offset: s.done.add((path(r),)+s.rng(r))
                        elif ln and l.extent.start.offset==e[0].extent.start.offset: s.site(e[1],ln,ty(l.type),'cmp'); s.done.add((path(l),)+s.rng(l))
                        elif rn and r.extent.start.offset==e[1].extent.start.offset: s.site(e[0],rn,ty(r.type),'cmp'); s.done.add((path(r),)+s.rng(r))
                elif op in ('&&','||'):
                    for x in e: s.truth(x)
        elif k==K.COMPOUND_ASSIGNMENT_OPERATOR:
            e=kids(c)
            if e: s.addr(e[0],'compound')
        elif k==K.UNARY_OPERATOR:
            e=kids(c)
            if e:
                t=s.text(path(c))[c.extent.start.offset:c.extent.start.offset+2] if path(c).startswith(PRE) else b''
                if t[:1]==b'!': s.truth(e[0])
                elif t[:1]==b'&' or t in(b'++',b'--') or s.text(path(c))[c.extent.end.offset-2:c.extent.end.offset] in (b'++',b'--') if path(c).startswith(PRE) else False: s.addr(e[0],'&')
        elif k in (K.IF_STMT,K.WHILE_STMT,K.CONDITIONAL_OPERATOR):
            e=kids(c)
            if e: s.truth(e[0])
        elif k==K.INIT_LIST_EXPR: s.initlist(c)
        elif k in CASTS and ty(c.type) and not refcast(c):
            # a chain not already part of a flow
            f=path(c)
            if f.startswith(PRE):
                co,_=s.core(c); r=s.rng(co)
                if (f,)+r not in s.done and co!=c: s.site(c,None,ty(c.type),'cast')
        elif k in CASTS and refcast(c): s.addr(kids(c)[-1],'ref cast') if kids(c) else None
        elif k in (K.DECL_REF_EXPR,):
            r=c.referenced
            if r is not None and r.kind in (K.FUNCTION_DECL,K.CXX_METHOD) : s.fnref(c,r,parent)
        if k in (K.DECL_REF_EXPR,K.MEMBER_REF_EXPR,K.CALL_EXPR):
            n=s.value_node(c); f=path(c)
            if n and f.startswith(PRE) and ty(c.type) not in (None,'bool','void','fn'):
                r=(f,)+s.rng(c)
                if r not in s.done:
                    if parent is not None and parent.kind==K.COMPOUND_STMT: pass
                    else: s.site(c,None,ty(c.type),'use')
        if k==K.LAMBDA_EXPR: fn=None
        for x in c.get_children(): s.walk(x,c,fn)
    def truth(s,e):
        while e.kind in (E,K.PAREN_EXPR) and len(kids(e))==1: e=kids(e)[0]
        if s.value_node(e) and path(e).startswith(PRE): s.done.add((path(e),)+s.rng(e))
    def addr(s,e,why):
        while e.kind in (E,K.PAREN_EXPR) and len(kids(e))==1: e=kids(e)[0]
        if e.kind in(K.DECL_REF_EXPR,K.MEMBER_REF_EXPR): s.freeze(s.value_node(e),why)
    def fnref(s,c,r,parent):
        p=parent; key=s.fkey(r)
        if (path(c),c.extent.start.offset) in s.callees: return
        s.refs.append((key,c,parent))
    def initlist(s,c):
        t=c.type.get_canonical()
        e=kids(c)
        if t.kind==T.CONSTANTARRAY and ty(t.element_type)=='fn':
            for x in e: s.fnflow(x,c.type.element_type if c.type.element_type.kind!=T.INVALID else t.element_type)
        if t.kind==T.RECORD:
            fs=list(t.get_fields()); 
            b=s.bases.get(t.spelling)
            if b or len(e)>len(fs): 
                for x in fs: s.freeze(s.node(x),'init list')
                return
            for x,f in zip(e,fs):
                if ty(f.type)=='fn': s.fnflow(x,f.type)
                if ty(f.type) and x.kind!=K.INIT_LIST_EXPR and ty(x.type): s.site(x,s.node(f),ty(f.type),'field init')
    def function(s,c):
        if c.kind==K.FUNCTION_DECL: s.byname.setdefault(c.spelling,c)
        ps=list(c.get_arguments()); key=s.fkey(c)
        if not path(c).startswith(PRE): return
        a,e=s.fnhead(c); s.decl(c,('R',key),c.result_type,a,e)
        for i,p in enumerate(ps):
            if p.spelling: en=p.location.offset
            else: en=p.extent.end.offset
            s.decl(p,('P',key,i),p.type,p.extent.start.offset,en)
        if s.tmpl:
            s.freeze(('R',key),'template'); [s.freeze(('P',key,i),'template') for i in range(len(ps))]
    def run(s):
        s.done=set(); s.tmpl=0; s.callees=set(); s.refs=[]
        top=[c for c in s.u.cursor.get_children() if path(c).startswith(PRE)]
        def names(c):
            for x in c.get_children():
                if x.kind==K.FUNCTION_DECL: s.byname.setdefault(x.spelling,x)
                elif x.kind==K.NAMESPACE: names(x)
                elif x.kind in(K.STRUCT_DECL,K.CLASS_DECL) and x.is_definition():
                    b=[y for y in x.get_children() if y.kind==K.CXX_BASE_SPECIFIER]
                    if b: s.bases[x.type.get_canonical().spelling]=b[0].type.get_canonical().spelling
        for c in top:
            if c.kind==K.NAMESPACE: names(c)
        for c in top: s.walk(c,None,None)
        # functions used as values: their signature is part of another type
        return s
    refsites=None
    def refctx(s,c,parent): return (path(c).replace(PRE,''),c.extent.start.offset,s.text(path(c))[max(0,c.extent.start.offset-60):c.extent.end.offset+3].decode(errors='replace') if path(c).startswith(PRE) else '')
def go(p):
    HELP.clear();TXT.clear()
    t=TU(p); t.refsites=set()
    try: t.run()
    except Exception as e:
        import traceback; return p,traceback.format_exc()
    return p,(t.sites,t.decls,t.frozen,t.refsites,t.bases)
if __name__=='__main__':
    import idiomatic
    sys.setrecursionlimit(10000)
    w=idiomatic.working_tree({})
    fs=sys.argv[1:] or [p for p in __import__('glob').glob('src/s3re/**/*.cpp',recursive=True)]
    fs=[p.replace('\\','/') for p in fs]
    gen={p for p,r in w.items() if r['generated']}
    fs=[p for p in fs if p not in gen]
    sites=set();decls=collections.defaultdict(set);frozen=collections.Counter();refs=set();bases={}
    t0=time.time()
    with ProcessPoolExecutor(12) as ex:
        for p,o in ex.map(go,fs):
            if isinstance(o,str): print(p,o[-400:]);continue
            sites|=o[0]; [decls[k].update(v) for k,v in o[1].items()]; frozen.update(o[2]); refs|=o[3]; bases.update(o[4])
    pickle.dump((sites,dict(decls),frozen,refs,bases),open(S+'/flows.pkl','wb'))
    print(len(sites),'sites',len(decls),'nodes',len(refs),'function refs',round(time.time()-t0),'s')
    print(collections.Counter(x[12] for x in sites).most_common()); print(collections.Counter(w for n,w in frozen).most_common())
    if len(fs)<4:
        for x in sorted(sites,key=lambda x:x[:3])[:60]: print(x[0][len(PRE):],x[1:5],x[5] and x[5][0]+str(x[5][1])[-40:],x[6],'=>',x[7] and x[7][0]+str(x[7][1])[-40:],x[8],x[9:])
