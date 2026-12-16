#!/usr/bin/env python3
"""Finds side effects lost when functions were made `void`.

    python tools/lost_side_effects.py <old commit or tree>

For every function of src/ that returns nothing now and returned something in
<old>, prints the calls, ++/-- and member assignments of the old body that the
new one doesn't have (names may have changed: check each line by hand).
"""
import re,glob,subprocess,sys,collections
OLD=sys.argv[1]
changed=subprocess.run(['git','diff','--name-only',OLD,'--','src'],capture_output=True,text=True).stdout.split()
H=re.compile(r'^(?:template <[^\n]*>\n)?(?:inline |static |constexpr )*((?:[\w:]+(?:<[^\n>]*>)?[ *&]+)+?)((?:__\w+ )?)(\w+)\(([^;{}]*)\)(?: const)?(?: noexcept)?\s*\{',re.M)
def strip(s):
    s=re.sub(r'//[^\n]*','',s);s=re.sub(r'/\*.*?\*/','',s,flags=re.S);return re.sub(r'"(?:[^"\\\n]|\\.)*"','""',s)
def funcs(s):
    r={}
    for m in H.finditer(s):
        e=s.find('\n}',m.end())
        r.setdefault((m[3],len(m[4].split(','))),(m[1].strip(),s[m.end():e]))
    return r
CAST=re.compile(r'^(static_cast|reinterpret_cast|const_cast|sizeof|offsetof|if|while|for|switch|return|decltype|alignof|defined|catch|AsElement|Address|WorldAddress|Pointer|As|RawAt\w*|get|data|size|Lo|Hi|LowByte|int|bool|unsigned|U|Dword|MapSize|TileOffset)$')
def effects(b):
    c=collections.Counter()
    for m in re.finditer(r'([\w]+|\]|\)|>)\s*\(',b):
        t=m[1]
        if t=='>':
            pre=b[:m.start()+1];d=0;i=len(pre)-1
            while i>=0:
                if pre[i]=='>' and pre[i-1]!='-':d+=1
                elif pre[i]=='<':
                    d-=1
                    if d==0:break
                i-=1
            n=re.search(r'(\w+)$',pre[:i]);t=n[1] if n else '>'
            if 'cast' in t:continue
        elif t==')':
            # if (..)(..) / while (..) (..)
            pre=b[:m.start()+1];d=0;i=len(pre)-1
            while i>=0:
                d+=(pre[i]==')')-(pre[i]=='(')
                if d==0:break
                i-=1
            n=re.search(r'(\w+)\s*$',pre[:i])
            if n and n[1] in('if','while','for','switch'):continue
            t=')('+(n[1] if n else '')
        if CAST.match(t):continue
        c[t]+=1
    c['++/--']=len(re.findall(r'\+\+|--',b))
    c['member=']=len(re.findall(r'(?:->|\.|\])\s*\w*\s*(?:[+\-*/|&^]|<<|>>)?=(?!=)',b))
    return c
new={};n=0
for f in changed:
    try:a=subprocess.run(['git','show',OLD+':'+f],capture_output=True).stdout.decode('utf8','replace');s=open(f,encoding='utf8').read()
    except OSError:continue
    fa,fb=funcs(strip(a)),funcs(strip(s))
    for k,(t,b) in fb.items():
        if not re.fullmatch(r'(static |inline )*void',t) or k not in fa or re.fullmatch(r'(static |inline )*void',fa[k][0]):continue
        n+=1
        lost=effects(fa[k][1])-effects(b)
        if lost:print(f.split('/')[-1],k[0],dict(lost))
print(n,'functions compared')
