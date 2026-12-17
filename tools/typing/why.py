import os
import io,contextlib,sys
sys.argv=['x']
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'infer2.py')).read().split("MAP={")[0])
left=collections.Counter();ex=collections.defaultdict(list)
wy=collections.defaultdict(set)
for n,w in frozen: wy[find(n)].add(w)
for n in decls:
    if n[0] in 'PR' and n[1] in hand: wy[find(n)].add('hand fn type')
tot=0
for e in S2:
    f,A,B,a,b,c,ct,d,dt,n,simple,lit,ctx=e
    x=typ[c] if c else ct; y=typ[d] if d else dt
    k=cost(e,typ)
    if not k: continue
    tot+=k
    o=[]
    for r,t in((c,x),(d,y)):
        if r is None: o.append('fixed '+('untyped' if t in UNT else 'typed'))
        elif t not in UNT: o.append('typed node')
        elif ok[r]: o.append('FREE untyped '+r[0])
        else: o.append('blocked '+r[0]+':'+','.join(sorted(wy[r])or ['decl text']))
    left[(ctx,)+tuple(o)]+=k; ex[(ctx,)+tuple(o)].append((f[len(PRE):],text(f)[:a].count(b'\n')+1,text(f)[A:B].decode(errors='replace')[:90],x,y))
for k,n in left.most_common(34):
    print(n,k)
    import random; random.seed(1)
    for z in random.sample(ex[k],min(3,len(ex[k]))): print('      ',z)
