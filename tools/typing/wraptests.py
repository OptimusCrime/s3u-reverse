"""Put test-only code under #if S3RE_WITH_TESTS. wraptests.py [--write]"""
import os
import sys,collections,re,subprocess
from concurrent.futures import ProcessPoolExecutor
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from tu import *
def work(p):
    f0=R+'/'+p; s=open(f0,encoding='utf8').read(); b=open(f0,'rb').read()
    if '\r' in s or 'S3RE_TEST(' not in s: return p,None,[]
    u=parse(p)  # tests off
    items=[]  # (start,end,cursor,anon,parentEnd)
    def collect(ns,anon):
        for c in ns.get_children():
            if str(c.location.file or '').replace('\\','/')!=f0: continue
            if c.kind==K.NAMESPACE:
                a=anon or not c.spelling or 'anonymous' in c.spelling
                collect(c,a); NS.append((c.extent.start.offset,c.extent.end.offset,a and not anon))
            elif c.kind==K.LINKAGE_SPEC: collect(c,anon)
            else: items.append((c.extent.start.offset,c.extent.end.offset,c,anon))
    NS=[]; collect(u.cursor,False)
    if not items: return p,None,[]
    idx={}
    for i,it in enumerate(items): idx.setdefault(it[2].canonical.hash,i); idx[it[2].hash]=i
    # members of types / enumerators belong to their item
    owner={}
    def own(c,i):
        owner[c.hash]=i; owner[c.canonical.hash]=i
        for d in c.get_children():
            if d.kind in (K.ENUM_CONSTANT_DECL,K.FIELD_DECL,K.CXX_METHOD,K.STRUCT_DECL,K.ENUM_DECL,K.CONSTRUCTOR,K.TYPE_ALIAS_DECL,K.VAR_DECL,K.CLASS_DECL,K.DESTRUCTOR,K.FUNCTION_TEMPLATE): own(d,i)
    for i,it in enumerate(items): own(it[2],i)
    spans=sorted({(a,e) for a,e,_,_ in items})
    refs=collections.defaultdict(set)
    def scan(c,i):
        r=c.referenced
        if r is not None:
            for h in (r.hash,r.canonical.hash):
                if h in owner and owner[h]!=i: refs[i].add(owner[h])
        t=c.type.get_declaration() if c.type.kind!=T.INVALID else None
        if t is not None:
            for h in (t.hash,t.canonical.hash):
                if h in owner and owner[h]!=i: refs[i].add(owner[h])
        for d in c.get_children(): scan(d,i)
    for i,it in enumerate(items): scan(it[2],i)
    # names used textually inside an item (templates, macros)
    names=collections.defaultdict(set)
    for i,it in enumerate(items):
        if it[2].spelling: names[it[2].spelling].add(i)
    for i,it in enumerate(items):
        for w in set(re.findall(rb'\w+',re.sub(rb'//[^\n]*',b'',b[it[0]:it[1]]))):
            for j in names.get(w.decode(),()):
                if j!=i: refs[i].add(j)
    isT=[b[a:a+10]==b'S3RE_TEST(' for a,_,_,_ in items]
    def close(S0):
        S0=set(S0); q=list(S0)
        while q:
            for j in refs[q.pop()]:
                if j not in S0: S0.add(j); q.append(j)
        return S0
    game=close(i for i,it in enumerate(items) if not it[3] and not isT[i])
    tests=close(i for i in range(len(items)) if isT[i])
    only=[isT[i] or (items[i][3] and i in tests and i not in game) for i in range(len(items))]
    dead=[items[i][2].spelling for i in range(len(items)) if items[i][3] and i not in tests and i not in game and items[i][2].spelling]
    byspan={}
    for (a,e,_,_),o in zip(items,only): byspan[(a,e)]=byspan.get((a,e),True) and o
    # drop spans inside others
    L=[]
    for a,e in sorted(byspan,key=lambda x:(x[0],-x[1])):
        if L and e<=L[-1][1]: 
            if not byspan[(a,e)]: L[-1][2]=False
            continue
        L.append([a,e,byspan[(a,e)]])
    # whole anonymous namespaces that are test-only become one
    for na,ne,top in sorted(NS):
        if not top: continue
        ins=[x for x in L if na<=x[0] and x[1]<=ne]
        if ins and all(x[2] for x in ins):
            k=L.index(ins[0]); L[k:k+len(ins)]=[[na,ne,True]]
    txt=b.decode('utf8') if len(s)==len(b) else None
    lines=b.split(b'\n'); starts=[0]
    for l in lines: starts.append(starts[-1]+len(l)+1)
    import bisect
    line=lambda o: bisect.bisect_right(starts,o)-1
    runs=[]
    for a,e,o in L:
        la,le=line(a),line(e-1 if e else e)
        if runs and runs[-1][2] and o and all(not x.strip() or x.startswith(b'//') for x in lines[runs[-1][1]+1:la]): runs[-1][1]=le
        else: runs.append([la,le,o])
    # anything between two items that is not covered (a namespace brace) keeps runs apart
    stack=0; inif=[False]*len(lines); st=[]
    for i,l in enumerate(lines):
        x=l.strip()
        if x.startswith(b'#if'): st.append(b'S3RE_WITH_TESTS' in x and b'!' not in x)
        inif[i]=any(st)
        if x.startswith(b'#endif') and st: st.pop()
    out=[]
    for la,le,o in runs:
        if not o or inif[la]: continue
        if any(l.strip().startswith(b'#if') for l in lines[la:le+1])!=any(l.strip().startswith(b'#endif') for l in lines[la:le+1]): continue
        while la>0 and (lines[la-1].startswith(b'//') or (not lines[la-1].strip() and la>1 and lines[la-2].startswith(b'//') )) : la-=1
        out.append((la,le))
    for la,le in reversed(out): lines[la:le+1]=[b'#if S3RE_WITH_TESTS']+lines[la:le+1]+[b'#endif  // S3RE_WITH_TESTS']
    return p,(b'\n'.join(lines) if out else None),dead
if __name__=='__main__':
    fs=sys.argv[2:] or [f for f in subprocess.run(['git','grep','-l','S3RE_TEST(','--','src/s3re/game','src/s3re/msvc6','src/s3re/watcom','src/s3re/thirdparty'],capture_output=True,text=True,cwd=R).stdout.split() if f.endswith('.cpp') and not f.endswith('_tests.cpp')]
    n=0
    with ProcessPoolExecutor(14) as ex:
        for p,t,dead in ex.map(work,fs):
            if dead: print('dead?',p[9:],dead[:8])
            if t:
                n+=1
                if sys.argv[1:2]==['--write']: open(R+'/'+p,'wb').write(t)
    print(n,'files')
