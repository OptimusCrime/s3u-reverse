"""choose types, rewrite. usage: infer2.py [--write] [--fields]   bans in bans.pkl
hints: build/typing/hints.txt, lines `Struct::field full::Class`: fields whose class is known (a comment says so);
`Function(2) full::Class`: a parameter (0 is self, 1 edx), `Function() full::Class`: the result
--fields: lists the untyped fields by the number of casts their uses need, with the classes they are cast to"""
import os
import sys,pickle,re,collections,os,glob
S=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/build/typing'
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/'); PRE=R+'/src/s3re/'
sys.path.insert(0,R+'/tools'); import idiomatic
os.chdir(R)
gen={R+'/'+p for p,r in idiomatic.working_tree({}).items() if r['generated']}
sites,decls,frozen,refs,bases=pickle.load(open(S+'/flows.pkl','rb'))
def top(t): return t[:-5].rstrip() if t and t.endswith('*const') else t   # a pointer's own const doesn't matter
sites=[x[:6]+(top(x[6]),x[7],top(x[8]))+x[9:] for x in sites]
decls={n:{d[:4]+(top(d[4]),)+d[5:] for d in v} for n,v in decls.items()}
bans=pickle.load(open(S+'/bans.pkl','rb')) if os.path.exists(S+'/bans.pkl') else set()
UNT={'int','void *','const void *','unsigned char *','const unsigned char *'}
par={}
def find(n):
    while par.get(n,n)!=n: n=par[n]
    return n
def union(a,b):
    a,b=find(a),find(b)
    if a!=b: par[a]=b
fz={n for n,w in frozen}
for x in refs:
    if x[1].startswith('same as ') and x[1][8:]!='?':
        # two functions that must share one type
        a,b=x[0],x[1][8:]
        for i in range(12):
            if ('P',a,i) in decls and ('P',b,i) in decls: union(('P',a,i),('P',b,i))
        union(('R',a),('R',b))
hand={x[0] for x in refs if x[1].startswith('hand') or x[1]=='same as ?'}
for n in decls:
    if n[0] in 'PR' and n[1] in hand: fz.add(n)
genmeth=set()
for x in sites:
    f,A,B,a,b,cn,ct,dest,dt,n,simple,lit,ctx=x
    if f.endswith('_methods.h') and cn and dest and (cn[0]=='P' or cn[0]=='R'):
        union(cn,dest); genmeth.add(cn if cn[0]=='P' else dest)
def isauto(n): return any(d[3] and d[3].startswith('auto') for d in decls.get(n,()))
autoinit=set()
for x in sites:
    f,A,B,a,b,cn,ct,dest,dt,n,simple,lit,ctx=x
    if ctx=='init' and dest and cn and A==a and B==b and isauto(dest): union(cn,dest); autoinit.add(dest)
members=collections.defaultdict(list)
for n in decls: members[find(n)].append(n)
starts=collections.Counter((d[0],d[1]) for n,v in decls.items() for d in {(q[0],q[1]) for q in v})
txt={}
def text(f):
    if f not in txt: txt[f]=open(f,'rb').read()
    return txt[f]
old={};ok={}
for r,ms in members.items():
    t=set();good=True
    for n in ms:
        if n in fz or n in bans: good=False
        for d in decls[n]:
            t.add(d[4])
            if n in genmeth and d[0].endswith('.h'): continue
            if d[0] in gen: continue
            if d[3] is None: good=False
            elif d[3].startswith('auto'):
                if n not in autoinit: good=False
            elif starts[(d[0],d[1])]>1: good=False
            elif b'constexpr' in text(d[0])[max(0,d[1]-30):d[1]].split(b'\n')[-1]: good=False
    if len(t)!=1: good=False
    old[r]=sorted(t)[0]; ok[r]=good and old[r] in UNT
for n in list(fz)+list(bans):
    if find(n) in ok: ok[find(n)]=False
def strip(t): return t[6:] if t.startswith('const ') else t
def isbase(d,b):
    for _ in range(12):
        if d==b: return True
        d=bases.get(d)
        if d is None: return False
def conv(f,t):
    if f==t: return 0
    if f is None or t is None: return 0
    if f=='int' or t=='int': return 1
    if 'bool' in (f,t) or 'fn' in (f,t) or 'void' in (f,t): return 1 if f=='fn' or t=='fn' else 0
    if t=='const void *': return 0
    fc,tc=f.startswith('const '),t.startswith('const ')
    if t=='void *': return 2 if fc else 0
    c=2 if fc and not tc else 0
    a,b=strip(f)[:-2],strip(t)[:-2]
    if a==b: return c
    if isbase(a,b): return c
    return c+1
def cand(t,files):
    if t in UNT or t in(None,'fn','bool','void') or not t.endswith(' *') or t.count('*')>1 or '(' in t.replace('(anonymous namespace)','') or '<' in t or 'type-parameter' in t: return False
    if '(anonymous' in t: return len(files)==1 and next(iter(files)).endswith('.cpp')
    b=strip(t)[:-2]
    return (b.startswith('s3re::') and not b.endswith('GfxDword')) or t=='const char *'
adj=collections.defaultdict(list); nodefiles=collections.defaultdict(set)
for n,v in decls.items():
    for d in v: nodefiles[find(n)].add(d[0])
S2=[]
for x in sites:
    f,A,B,a,b,cn,ct,dest,dt,n,simple,lit,ctx=x
    if f in gen: continue
    c=find(cn) if cn in decls else None; d=find(dest) if dest in decls else None
    if c is not None: nodefiles[c].add(f)
    if d is not None: nodefiles[d].add(f)
    if c is None and d is None: continue
    if c==d: continue
    e=(f,A,B,a,b,c,ct,d,dt,n,simple,lit,ctx); S2.append(e)
    if c: adj[c].append(e)
    if d: adj[d].append(e)
TEST=0.25   # a cast in test code weighs less
regions={}
def intest(f,a):
    if f not in regions:
        s=text(f); out=[]; st=[]
        if f.endswith('_tests.cpp') or 'test_kit' in f or '/test/' in f or '/host/' in f: out=[(0,len(s))]
        else:
            for m in re.finditer(rb'^[ \t]*#[ \t]*(if\w*|endif)\b([^\n]*)',s,re.M):
                if m[1]!=b'endif': st.append((m.start(),b'S3RE_WITH_TESTS' in m[2]))
                elif st:
                    b,w=st.pop()
                    if w: out.append((b,m.end()))
        regions[f]=out
    return any(x<=a<y for x,y in regions[f])
# helpers for any type, whose name says so, and what only test code uses stay as they are
GENERIC={'GameNew','Bytes','Hash','Record','AddressOf','StringFromChars','MessageBoxText','Address','Addr','Norm'}
for r,ms in members.items():
    if all(intest(d[0],d[1]) for n in ms for d in decls[n]) or any(n[0] in 'PR' and re.findall(r'@F@(\w+)',n[1])[-1:] and re.findall(r'@F@(\w+)',n[1])[-1] in GENERIC for n in ms): ok[r]=False
typ=dict(old)
def cost(e,ty): return cost1(e,ty)*(TEST if intest(e[0],e[1]) else 1)
def cost1(e,ty):
    f,A,B,a,b,c,ct,d,dt,n,simple,lit,ctx=e
    x=ty.get(c,ct) if c else ct; y=ty.get(d,dt) if d else dt
    if (not c or x==old[c]) and (not d or y==old[d]): return n
    if lit: return 0
    return conv(x,y)
def bonus(r,t):
    if t in UNT: return 0
    return -0.6 if any(n[0]=='P' and n[2]==0 for n in members[r]) else -0.3
hinted={}
why_frozen=collections.defaultdict(set)
for n,w in frozen: why_frozen[n].add(w)
def fname(n):
    if n[0]=='F': return '::'.join(re.findall(r'@(?:S|FI)@([^@]+)',n[1])[-2:])
    f=re.findall(r'@F@(\w+)',n[1]); f=f[-1] if f else '?'
    return f'{f}({n[2] if n[0]=="P" else ""})'
if os.path.exists(S+'/hints.txt'):
    H=dict(l.split(None,1) for l in open(S+'/hints.txt').read().split('\n') if l.strip() and l[0]!='#')
    used=set()
    for n in list(decls):
        if n[0] in 'FPR' and fname(n) in H:
            r=find(n); w=H[fname(n)].strip()+' *'; used.add(fname(n))
            hard={y for q in members[r] for y in why_frozen.get(q,())}-{'&','init list','ref cast','chained ='}
            if hard or old[r] not in UNT: print('hint not possible:',fname(n),old.get(r),hard); continue
            if hinted.get(r,w)!=w: print('hints disagree:',fname(n),w,hinted[r]); continue
            hinted[r]=w; typ[r]=w
    for h in sorted(set(H)-used): print('hint without a field:',h)
if '--fields' in sys.argv:
    use=collections.defaultdict(collections.Counter)
    for e in S2:
        for me,ot in ((e[5],e[8]),(e[7],e[6])):
            if me and ot and ot!=old[me]: use[me][ot]+=1
    rows=[]
    for r,u in use.items():
        fs=[fname(n) for n in members[r] if n[0]=='F']
        if fs and old[r] in UNT and r not in hinted: rows.append((sum(v for k,v in u.items() if k not in UNT),sum(u.values()),'' if ok[r] else 'FROZEN',', '.join(sorted(fs)[:4]),dict(u.most_common(4))))
    for x in sorted(rows,key=lambda x:(-x[0],-x[1])): print(*x)
    sys.exit()
def solve():
    order=[r for r in ok if ok[r] and r not in hinted]
    for it in range(25):
        ch=0
        for r in order:
            cs={old[r],typ[r]}
            for e in adj[r]:
                c,d=e[5],e[7]
                o=(typ[d] if d else e[8]) if c==r else (typ[c] if c else e[6])
                if cand(o,nodefiles[r]): cs.add(o); cs.add(strip(o))
            if len(cs)==1: continue
            best=None
            for t in cs:
                s0=typ[r]; typ[r]=t; v=sum(cost(e,typ) for e in adj[r])+bonus(r,t); typ[r]=s0
                k=(v,t!=typ[r],t)
                if best is None or k<best: best=k
            if best[2]!=typ[r]: typ[r]=best[2]; ch+=1
        print('iteration',it,ch,'changes',file=sys.stderr)
        if not ch: break
solve()
for r,w in hinted.items():
    live=[e for e in adj[r] if not intest(e[0],e[1])]; d=sum(cost1(e,typ)-e[9] for e in live); dt=sum(cost1(e,typ)-e[9] for e in adj[r])-d
    print(f'hint {d:+d} casts ({dt:+d} in tests)',[fname(n) for n in members[r] if n[0] in 'FPR'][0],w)
changed={r for r in typ if typ[r]!=old[r]}
live=[e for e in S2 if not intest(e[0],e[1])]; before=sum(e[9] for e in live); after=sum(cost1(e,typ) for e in live)
print(len(changed),'groups retyped;',sum(len(members[r]) for r in changed),'declarations; casts in flows',before,'->',after)
print(collections.Counter(n[0] for r in changed for n in members[r]), collections.Counter((old[r]) for r in changed))
MAP={'unsigned int':'std::uint32_t','int':'std::int32_t','unsigned short':'std::uint16_t','unsigned char':'std::uint8_t','char':'char','void':'void'}
kindof={}
defined=collections.defaultdict(set); incl={}
for f in glob.glob('src/s3re/**/*',recursive=True):
    f=f.replace('\\','/')
    if f.endswith(('.h','.cpp')):
        s=text(R+'/'+f).decode('utf8',errors='replace')
        for m in re.finditer(r'^\s*(struct|class|union)\s+(?:__declspec\([^)]*\)\s*|alignas\(\w+\)\s*)?(\w+)\b[^;{()]*\{',s,re.M): kindof.setdefault(m[2],m[1]); defined[f].add(m[2])
        for m in re.finditer(r'^\s*(?:struct|class|union)\s+(\w+);',s,re.M): defined[f].add(m[1])
        for m in re.finditer(r'\b(?:struct|class|union)\s+(\w+);',s): defined[f].add(m[1])
        incl[f]=['src/s3re/'+x for x in re.findall(r'#include "([^"]+)"',s)]
vis={}
def visible(f,seen=None):
    if f in vis: return vis[f]
    out=set(); st=[f]; seen=set()
    while st:
        g=st.pop()
        if g in seen: continue
        seen.add(g); out|=defined.get(g,set()); st+=incl.get(g,[])
    vis[f]=out; return out
need=collections.defaultdict(set)
def spell(t,f,sc=''):
    if t=='int': return 'std::uintptr_t'
    c='const ' if t.startswith('const ') else ''; b=strip(t)[:-2].rstrip()
    if t.endswith('**') or not t.endswith(' *'): return re.sub(r' \*','*',t)
    if b in MAP: return c+MAP[b]+'*'
    if b.startswith('s3re::') and '(anonymous' not in b:
        nm=b.split('::')[-1]
        if nm not in visible(f[len(R)+1:]): need[f].add(b)
    b=b.replace('(anonymous namespace)::','')
    parts=[p for p in sc.split('::') if p]
    for k in range(len(parts),0,-1):
        p='::'.join(parts[:k])+'::'
        if b.startswith(p): b=b[len(p):]; break
    return c+b+'*'
edits=collections.defaultdict(dict)  # file -> {(start,end): (text, nodes)}
def scope_at(f): 
    m=re.findall(rb'^namespace ([\w:]+) \{',text(f),re.M)
    return m[0].decode() if m else ''
for r in changed:
    for n in members[r]:
        for d in decls[n]:
            f,a,b,tt,t,sc,name,lex=d
            if f in gen or (n in genmeth and f.endswith('.h')) or tt is None or tt.startswith('auto'): continue
            raw=text(f)[a:b].decode(); pre=text(f)[max(0,a-6):a]
            s0=a; new=spell(typ[r],f,sc); trail=raw[len(raw.rstrip()):]
            tail=raw[len(tt):].strip()   # a top-level const after the type
            if pre==b'const ':
                s0=a-6
                if old[r]=='int': tail='const'
            edits[f][(s0,b)]=(new+(' '+tail if tail else '')+(trail if trail else ''),{r})
for e in S2:
    f,A,B,a,b,c,ct,d,dt,n,simple,lit,ctx=e
    if not((c in changed) or (d in changed)): continue
    x=typ[c] if c else ct; y=typ[d] if d else dt
    if lit or y is None or x is None: continue
    k=conv(x,y); nodes={q for q in (c,d) if q in changed}
    sc=scope_at(f)
    if k==0:
        if A!=a or B!=b:
            if simple: edits[f][(A,a)]=('',nodes); edits[f][(b,B)]=('',nodes)
            else:
                edits[f][(A,a)]=(f'reinterpret_cast<{spell(y,f,sc)}>(',nodes); edits[f][(b,B)]=(')',nodes)
        continue
    if k>=2:
        base=strip(y); cy='const '+base
        if strip(x)==base: p,q=f'const_cast<{spell(y,f,sc)}>(',')'
        else: p,q=f'const_cast<{spell(y,f,sc)}>(reinterpret_cast<{spell(cy,f,sc)}>(','))'
    else: p,q=f'reinterpret_cast<{spell(y,f,sc)}>(',')'
    edits[f][(A,a)]=(p,nodes); edits[f][(b,B)]=(q,nodes)
pickle.dump({r:members[r] for r in changed},open(S+'/changed.pkl','wb'))
if '--write' in sys.argv:
    lines=collections.defaultdict(set)  # (file,line) -> nodes
    for f,v in edits.items():
        s=text(f); out=[];pos=0;line=1
        hdr=''
        if need.get(f):
            by=collections.defaultdict(set)
            for b in need[f]: q=b.split('::'); by['::'.join(q[:-1])].add(q[-1])
            hdr=''.join(f'namespace {ns} {{ '+' '.join(f'{kindof.get(x,"struct")} {x};' for x in sorted(xs))+' }\n' for ns,xs in sorted(by.items()))
            m=list(re.finditer(rb'^#include [^\n]*\n',s,re.M)); ins=m[-1].end() if m else 0
            # only includes before the first namespace
            ns=re.search(rb'^namespace ',s,re.M)
            if ns and m: 
                q=[x for x in m if x.end()<=ns.start()]; ins=q[-1].end() if q else ns.start()
            v=dict(v); v[(ins,ins-0.5)]=(('\n'+hdr),set())
        for (a,b),(t,nodes) in sorted(v.items(),key=lambda i:(i[0][0],i[0][1])):
            if b<a: b=a
            if a<pos: print('overlap',f[len(PRE):],a,pos); continue
            out.append(s[pos:a]); line+=s[pos:a].count(b'\n')
            for k in range(0,s[a:b].count(b'\n')+1): lines[(f,line+t.count('\n')*0)]|=nodes
            out.append(t.encode()); line+=t.count('\n'); pos=b
        out.append(s[pos:]); n=b''.join(out)
        n=re.sub(rb'(?<!auto )(?:reinterpret|static)_cast<[\w:]+\*>\(nullptr\)',b'nullptr',n)
        open(f,'wb').write(n)
    pickle.dump(dict(lines),open(S+'/lines.pkl','wb'))
    print('wrote',len(edits),'files',sum(map(len,edits.values())),'edits; forward declarations in',len(need))
