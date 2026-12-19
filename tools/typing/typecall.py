"""S3RE_CALL_AS(a, F, Fn)(args) and Call0/1/..(kF, args) -> S3RE_CALL(a, F)(args). typecall.py [--write]"""
import os
import sys,collections,re,subprocess
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
import chains
from chains import peel,qual_ok,down_ok,drops_const,isptr,isint,canon,kids
import idiomatic
LIMIT=int(os.environ.get('LIMIT','0'))
INTS={T.UINT,T.INT,T.ULONG,T.LONG,T.USHORT,T.SHORT,T.UCHAR,T.SCHAR,T.CHAR_S,T.BOOL,T.ENUM}
def isnum(t): return canon(t).kind in INTS
NAMES={'unsigned int':'std::uint32_t','int':'std::int32_t','unsigned short':'std::uint16_t','short':'std::int16_t','unsigned char':'std::uint8_t','signed char':'std::int8_t'}
def spell(t):
    s=canon(t).spelling
    m=re.match(r'(const )?([a-z ]+?)((?: ?\*(?: ?const)?)*)$',s)
    if m and m[2] in NAMES: s=(m[1] or '')+NAMES[m[2]]+m[3]
    s=re.sub(r' \*','*',s)
    if 'anonymous' in s: s=re.sub(r'(?:\w+::)*\(anonymous namespace\)::','',s)
    return s.replace('s3re::game::','') if s.startswith(('s3re::game::','const s3re::game::')) else s
def casts(s): return len(re.findall(r'reinterpret_cast\s*<',s))
# Call(CallAddress(S3RE_CALL(a, F)), ...) and Call(S3RE_CALL(a, F), ...): a local
# wrapper that only forwards; CallAt<Fn>(CallAddress(S3RE_CALL(a, F)))(...)
WRAP=re.compile(r'((?:Call(?:This|\d|Cdecl\d?)?|ThisCall))\((?:CallAddress\()?S3RE_CALL\(([\w:]+),\s*([\w:]+)\)\)?\s*[,)]')
CALLAT=re.compile(r'CallAt<\w+>\((?:CallAddress\()?S3RE_CALL\(([\w:]+),\s*([\w:]+)\)\)?\)\s*\(')
HC={}
def headercodes():
    if not HC:
        import glob
        for f in glob.glob(R+'/src/s3re/**/*.h',recursive=True):
            for m in re.finditer(r'(\w+) = S3RE_CODE\((\w+), ([\w:]+)\)',open(f,encoding='latin1').read()): HC.setdefault(m[1],set()).add((m[2],m[3]))
    return {k:next(iter(v)) for k,v in HC.items() if len(v)==1}
def edits_of(p):
    chains.HELP.clear()
    try: u=parse(p)
    except Exception: return p,[],{},set()
    f0=R+'/'+p; s=open(f0,'rb').read().decode('latin1'); out=[]; why=collections.Counter()
    tonum=re.findall(r'std::uint(?:32|ptr)_t (\w+)\([^()]*\*\s*\w+\) \{[^}]{0,30}return [^}]*reinterpret_cast',s)
    tn=re.compile(r'(?<![\w.>:])(?:'+'|'.join(tonum)+r')\(') if tonum else None
    def weight(x): return casts(x)+(len(tn.findall(x)) if tn else 0)
    codes=dict((m[1],(m[2],m[3])) for m in re.finditer(r'(\w+) = S3RE_CODE\((\w+), ([\w:]+)\)',s))
    for k,v in headercodes().items(): codes.setdefault(k,v)
    fns={}; need=set()
    def collect(c):
        for d in c.get_children():
            if d.kind==K.FUNCTION_DECL: fns.setdefault(d.spelling,d)
            elif d.kind in (K.NAMESPACE,K.LINKAGE_SPEC): collect(d)
    collect(u.cursor)
    def txt(c): return s[c.extent.start.offset:c.extent.end.offset]
    def arg(a,pt):
        core,t,n,h=peel(a); raw=txt(a)
        if not raw: return None
        x=txt(core)
        if raw=='nullptr': return raw if isptr(pt) else None
        if raw=='0' and isptr(pt): return 'nullptr'
        simple=core.kind in chains.SIMPLE
        if canon(t)==canon(pt) or qual_ok(t,pt): return x
        if isptr(pt) and canon(t).kind in (T.CONSTANTARRAY,):
            if canon(t).element_type.get_canonical().spelling==re.sub('^const ','',canon(pt).get_pointee().spelling): return x
            return None
        if isnum(pt) and isnum(t):
            if canon(pt).kind in (T.BOOL,T.ENUM) or canon(t).kind==T.ENUM: return None
            if re.fullmatch(r'\d+u?|0x[0-9a-f]+u?|k[A-Z]\w*',x): return x
            return f'static_cast<{spell(pt)}>({x})'
        if isptr(pt) and isptr(t):
            if drops_const(t,pt): return None
            if '(' in canon(pt).spelling.replace('(anonymous namespace)',''): return None
            return f'{"static" if down_ok(t,pt) or canon(t).get_pointee().kind==T.VOID else "reinterpret"}_cast<{spell(pt)}>({x})'
        if isptr(pt) and isint(t) and '(' not in canon(pt).spelling.replace('(anonymous namespace)',''): return f'reinterpret_cast<{spell(pt)}>({x})'
        if isint(pt) and isptr(t): return f'reinterpret_cast<{spell(pt)}>({x})'
        return None
    def vararg(a):
        # An argument of `...`: passed as it is, so it must take one dword as
        # the hand-written type did (integers up to 32 bits, pointers, arrays);
        # a float or a 64-bit value would change the stack.
        t=canon(a.type)
        # (an object passed through `...` is copied, never converted: look
        # through the implicit nodes for its own type)
        for d in a.walk_preorder():
            if canon(d.type).kind==T.RECORD: return None
            if d.kind not in (K.UNEXPOSED_EXPR,K.CALL_EXPR) or txt(d)!=txt(a): break
        if t.kind==T.CONSTANTARRAY or isptr(t) or (t.kind in INTS and t.get_size()<=4): return txt(a) or None
        return None
    def visit(c,par):
        if c.kind==K.CALL_EXPR and c.location.file and str(c.location.file).replace('\\','/')==f0:
            a,b=c.extent.start.offset,c.extent.end.offset
            m=re.compile(r'S3RE_CALL_AS\((\w[\w:]*),\s*([\w:]+),([^;]*?)\)\(').match(s,a); ar=list(c.get_arguments()); mode=None
            if m: addr,F=m[1],m[2]; mode='as'
            elif c.referenced is not None and c.referenced.kind in (K.FUNCTION_DECL,K.FUNCTION_TEMPLATE) and ar:
                k=txt(ar[0]).split('::')[-1]
                w=WRAP.match(s,a)
                if w and c.spelling==w[1] and c.spelling!='CallAt': addr,F=w[2],w[3]; mode='helper'
                elif k in codes and re.match(r'(Call|CallThis|Call\d|CallCdecl|CallAt)$',c.spelling): addr,F=txt(ar[0]),codes[k][1]; mode='helper'
            if not mode:
                w=CALLAT.match(s,a)
                if w and s[b-1:b]==')': addr,F=w[1],w[2]; mode='as'
            if mode:
                d=fns.get(F.split('::')[-1]); new=None; r=''
                if d is None: r='not declared'; need.add((codes.get(addr.split('::')[-1],(addr,))[0],F))
                else:
                    ps=list(d.type.argument_types())
                    fast='__fastcall' in d.type.spelling or (len(ps)>1 and canon(ps[1]).spelling=='void *' and len(list(d.get_arguments()))>1 and list(d.get_arguments())[1].spelling in('edx',''))
                    A=ar[1:] if mode=='helper' else ar
                    if mode=='helper':
                        if len(ps)>1 and fast and len(A)==len(ps)-1: L=[(A[0],ps[0]),None]+list(zip(A[1:],ps[2:]))
                        elif len(ps)==1 and len(A)==1: L=[(A[0],ps[0])]
                        elif c.spelling=='CallCdecl' and len(A)==len(ps): L=list(zip(A,ps))
                        else: L=None
                    elif len(A)==2 and len(ps)==1 and str(d.type.spelling).find('fastcall')>=0 and txt(A[1])=='nullptr': L=[(A[0],ps[0])]  # no dummy EDX
                    elif d.type.is_function_variadic() and mode=='as' and len(A)>=len(ps):
                        L=list(zip(A,ps))+[(e,None) for e in A[len(ps):]]  # `...`: the fixed arguments, then the rest as they are
                    else: L=list(zip(A,ps)) if len(A)==len(ps) else None
                    if L is None: r='argument count'
                    else:
                        xs=['nullptr' if e is None else vararg(e[0]) if e[1] is None else arg(*e) for e in L]
                        if None in xs: r='argument type'
                        else:
                            rt=d.result_type; ct=c.type; call=f'S3RE_CALL({addr}, {F})('+', '.join(xs)+')'
                            unused=par is not None and par.kind in (K.COMPOUND_STMT,K.IF_STMT,K.FOR_STMT) and s[b:b+1]==';'
                            if unused or canon(rt)==canon(ct) or qual_ok(rt,ct): new=call
                            elif canon(rt).kind==T.VOID: r='result is void'
                            elif isnum(rt) and isnum(ct):
                                if canon(rt).get_size()>=canon(ct).get_size() and canon(ct).kind!=T.BOOL and canon(rt).kind!=T.BOOL: new=f'static_cast<{spell(ct)}>({call})'
                                else: r='result width'
                            elif (isptr(rt) and isint(ct)) or (isptr(ct) and isint(rt)): new=f'reinterpret_cast<{spell(ct)}>({call})'
                            elif isptr(rt) and isptr(ct) and not drops_const(rt,ct): new=f'{"static" if down_ok(rt,ct) or canon(rt).get_pointee().kind==T.VOID else "reinterpret"}_cast<{spell(ct)}>({call})'
                            else: r='result type'
                            if new:
                                g=weight(new)-weight(s[a:b])
                                if g>LIMIT: r=f'more casts';new=None
                if new is not None: out.append((a,b,new)); why['done '+mode]+=1
                else:
                    why[mode+' '+r]+=1
                    if '--why' in sys.argv: print(p[14:],c.extent.start.line,r,F,re.sub(r'\s+',' ',s[a:b])[:150],flush=True)
                if new is not None: return
        for d in c.get_children(): visit(d,c)
    for c in u.cursor.get_children():
        if str(c.location.file or '').replace('\\','/')==f0: visit(c,None)
    return p,out,why,need
if __name__=='__main__':

    fs=[f for f in subprocess.run(['git','grep','-lE','S3RE_CALL_AS|Call(This|[0-9]|Cdecl[0-9]?|At<[A-Za-z]+>)?\\((CallAddress\\()?((\\w+::)*k[A-Z]|S3RE_CALL)','--','src/s3re'],capture_output=True,text=True,cwd=R).stdout.split() if f.endswith('.cpp')]
    tot=collections.Counter(); n=0; NEED={}
    with ProcessPoolExecutor(14) as ex:
        for p,es,w,nd in ex.map(edits_of,fs):
            NEED[p]=nd; tot.update(w); s=open(R+'/'+p,'rb').read()
            for a,b,t in sorted(es,reverse=True): s=s[:a]+t.encode('latin1')+s[b:]; n+=1
            if es and '--write' in sys.argv: open(R+'/'+p,'wb').write(s)
            if '--show' in sys.argv:
                for a,b,t in es[:2]: print(p[14:],t[:200])
    print(n,tot.most_common())
    import pickle; pickle.dump(NEED,open(R+'/build/typing/need.pkl','wb'))
