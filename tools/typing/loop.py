"""apply infer2, build, ban what fails, repeat (at most N rounds)"""
import os
import subprocess,pickle,re,sys,os,collections
S=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/build/typing'
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/'); os.chdir(R)
CM=r'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
def sh(*a): return subprocess.run(a,capture_output=True,text=True,encoding='utf8',errors='replace').stdout
bans=set()
if os.path.exists(S+'/bans.pkl'): bans=pickle.load(open(S+'/bans.pkl','rb'))
for rnd in range(int(sys.argv[1])):
    sh('git','checkout','-q','src')
    print(sh(sys.executable,os.path.dirname(os.path.abspath(__file__))+'/infer2.py','--write')[-400:])
    g=sh(sys.executable,'tools/class_methods.py','gen'); sh(sys.executable,'tools/vtable_tables.py','gen')
    o=sh(CM,'--build','--preset',sys.argv[2] if len(sys.argv)>2 else 'release')
    open(S+f'/build{rnd}.txt','w',encoding='utf8').write(o)
    errs=set()
    for m in re.finditer(r'^\s*(?:\d+>)?(C:\\[^(\n]+)\((\d+)(?:,\d+)?\): error (C\d+): ([^\n\[]*)',o,re.M): errs.add((m[1].replace('\\','/'),int(m[2]),m[3],m[4].strip()))
    # later errors of a file often only follow from its first (a syntax error, an undeclared name)
    allerrs=errs; per=collections.defaultdict(list)
    for e in errs: per[e[0]].append(e)
    errs=set()
    for f,es in per.items():
        es.sort(key=lambda e:e[1]); cut=next((i for i,e in enumerate(es) if e[2] not in ('C2664','C2440','C2660')),len(es))
        errs|=set(es[:cut+1])
    print('round',rnd,len(allerrs),len(errs),'errors',collections.Counter(e[2] for e in errs).most_common(8), 'LNK',len(set(re.findall(r'error LNK\d+[^\n]{0,150}',o))))
    if not errs: print('builds' if 'error' not in o else 'other errors'); break
    lines=pickle.load(open(S+'/lines.pkl','rb')); changed=pickle.load(open(S+'/changed.pkl','rb'))
    L=collections.defaultdict(set)
    for (f,l),n in lines.items(): L[(f.lower(),l)]|=n
    new=set(); un=[]
    for f,l,c,t in errs:
        hit=set()
        for d in (0,1,-1,2,-2,3,4,5,6,-3):
            hit=L.get((f.lower(),l+d),set())
            if hit: break
        names={x for x in re.findall(r"'(?:[\w:<> *]*::)?(\w+)(?:'|\()",t)}
        if not hit or f.endswith('_methods.h') or f.endswith('callees.h'):
            hit={r for r,ms in changed.items() if any(n[1].split('@F@')[-1].split('#')[0] in names for n in ms if n[0] in 'PR')} or hit
        if not hit:
            src=open(f,encoding='utf8',errors='replace').read().split('\n')
            w=set()
            for k in (0,1,2,3,4,-1,-2,-3,-4,-5,-6,-8,-10):
                if 0<l+k<=len(src): w|={re.sub('^Original_','',x) for x in re.findall(r'\w+',src[l+k-1])}
                hit={r for r,ms in changed.items() if any((n[1].split('@F@')[-1].split('#')[0] if n[0] in 'PR' else n[1].split('@')[-1]) in w for n in ms)}
                if hit: break
            if not hit:   # a table of functions in this file
                w=set(re.findall(r'\w+',' '.join(src))) 
                hit={r for r,ms in changed.items() if False and any(n[0] in 'PR' and n[1].split('@F@')[-1].split('#')[0] in w for n in ms)}
        if not hit: un.append((f[len(R)+10:],l,c,t[:170]))
        new|=hit
    for r in new:
        bans|=set(changed.get(r,()))|{r}
    pickle.dump(bans,open(S+'/bans.pkl','wb'))
    print('bans',len(bans),'new groups',len(new),'unexplained',len(un)); 
    for u in un[:12]: print('   ',u)
    if not new: break
