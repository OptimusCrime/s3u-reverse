
import os
import sys,pickle,re,collections
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/'); S=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/build/typing'
sys.path.insert(0,R+'/tools'); import os; os.chdir(R)
import declare_callees as D, call_lint
_,_,constants,regs=call_lint.scan()
need=pickle.load(open(S+'/need.pkl','rb')); fails=collections.Counter(); n=0
for p,items in need.items():
    blocks=collections.defaultdict(list); types=set(); incs=set()
    for addr,F in sorted(items):
        try: ns,decl,t,q,inc=D.declaration(int(addr,16),regs)
        except Exception as e: fails[str(e)[:90]]+=1; continue
        if q.split('::')[-1]!=F.split('::')[-1]: fails['other name '+F+' '+q]+=1; continue
        blocks[ns].append(decl.split('  // ')[0]+'  // '+decl.split('  // ')[1].split()[0]); types|=t; incs|=inc
    if not blocks: continue
    s=open(p,encoding='utf8').read()
    fw=collections.defaultdict(list)
    for t in sorted(types):
        ns,_,b=t.rpartition('::'); fw[ns].append(f'struct {b};')
    txt='// The functions called here.\n'
    for ns in sorted(set(fw)|set(blocks)): txt+=f'namespace {ns} {{\n'+'\n'.join(fw.get(ns,[])+blocks.get(ns,[]))+f'\n}}  // namespace {ns}\n'
    i=re.search(r'^namespace s3re',s,re.M).start()
    # keep above a comment or a conditional directly in front of the namespace
    inc=''.join(f'#include {h if h[0]=="<" else chr(34)+h+chr(34)}\n' for h in sorted(incs) if h not in s)
    s=s[:i]+inc+('\n' if inc else '')+txt+'\n'+s[i:]
    open(p,'w',encoding='utf8',newline='\n').write(s); n+=sum(map(len,blocks.values()))
print(n,'declarations'); print(fails.most_common(30))
