#!/usr/bin/env python3
"""Independent input enumeration, positive witnesses, exact pair counts and small brute tests."""
from bisect import bisect_left
from hashlib import sha256
from itertools import combinations
from math import gcd,isqrt
from pathlib import Path
import subprocess as sp
from tempfile import TemporaryDirectory
import sys
import time

N=4*10**18
actual=[
    (2**5*17**6,7**11,2**5*3**6*7**8,3**7*13**7),
    (11**5*13**5,2**12*23**6,2**8*3**10*5**7,3**7*61**5),
]
check_digest="f80b74b8037ea83d1eb2685ee3f6b8bdaf3efc5ffb6b40ddbcc0f2cfbed083a3"

def require(b,msg):
    if not b: raise RuntimeError(msg)

def root(z,k):
    lo,hi=0,z+1
    while lo+1<hi:
        mid=(lo+hi)//2
        if mid**k<=z: lo=mid
        else: hi=mid
    return lo

def list5(limit):
    # Unique representation n = a^5 b6^6 b7^7 b8^8 b9^9.
    # No coprimality is imposed between a and the b's.
    def sf(x):
        return all(x%(i*i) for i in range(2,isqrt(x)+1))
    bound=limit-1
    choices={k:[(v,v**k) for v in range(1,root(bound,k)+1) if sf(v)] for k in range(6,10)}
    def expand(k,z,rad):
        if k==5:
            for a in range(1,root(bound//z,5)+1):
                yield z*a**5
            return
        for b,w in choices[k]:
            if z*w>bound: break
            if gcd(rad,b)==1: yield from expand(k-1,z*w,rad*b)
    vals=sorted(expand(9,1,1))
    require(len(vals)==len(set(vals)), "non-unique generation")
    return vals

def factors(x):
    require(x>=1,"domain")
    p=2
    while p*p<=x:
        t=0
        while x%p==0:
            t+=1
            x//=p
        if t: yield p,t
        p+=1
    if x>1:yield x,1

def full(x,r):
    return x>=1 and all(e>=r for _,e in factors(x))

def check_hits(hits,bound,r):
    require(len({t[:3] for t in hits})==len(hits),"duplicate triple")
    for a,b,c,d in hits:
        require(0<a<b<c<d<bound and a+b+c==d,"invalid interval, ordering or sum")
        require(gcd(a,b,c)==1 and all(full(x,r) for x in (a,b,c,d)),"invalid powers or gcd")

def trial(exe,high,r,q,t,dest,cap=None,low=1):
    before=time.monotonic()
    p=sp.run([str(exe),str(high),str(r),str(q),str(t),str(dest),str(cap or high),str(low)],
             check=True,capture_output=True,text=True)
    lines=p.stdout.splitlines()
    hits=[tuple(map(int,s.split()[1:5])) for s in lines if s.startswith('hit ')]
    check_hits(hits,high,r)
    require(len(hits)==int(lines[-2].split()[-1]),"count")
    if high>=N:
        print(p.stdout.strip())
        print("wall seconds %.3f"%(time.monotonic()-before))
    return hits,dict(zip(lines[-2].split()[::2],map(int,lines[-2].split()[1::2])))

def brute_tests(exe,dest):
    nt=0
    for high,r,cap,low in [(73,2,73,1),(777,2,777,1),(2809,2,1234,1000),(2810,2,1500,1000),
                           (6200,3,5900,1),(20147,4,20147,1),(400000,5,400000,1)]:
        vals=[x for x in range(1,high) if full(x,r)]
        valid=set(vals)
        want=[(a,b,c,a+b+c) for a,b,c in combinations([x for x in vals if x<cap],3)
              if low<=a+b+c and a+b+c in valid and gcd(a,b,c)==1]
        for q,t in [(1,1),(2,3),(5,7),(3,3)]:
            got,_=trial(exe,high,r,q,t,dest,cap,low)
            require(got==want and list(map(int,dest.read_text().split()))==vals,"brute force disagrees")
            nt+=1
    print("PASS",nt,"small brute comparisons")
    for bad in [[(32,32,64,128)], [(32,64,160,256)], [actual[0],actual[0]],
                [(0,1,31,32)], [(a,b,c,d+1) for a,b,c,d in actual],[(32,64,128,224)]]:
        try: check_hits(bad,N,5)
        except RuntimeError: continue
        raise RuntimeError("accepted corrupt witness")
    print("PASS six corrupted witness lists rejected")

def main(exe):
    with TemporaryDirectory() as temp:
        dest=Path(temp)/"values"
        brute_tests(exe,dest)
        vals=list5(N)
        require(len(vals)==60950 and vals[0]==1,"input count")
        check_hits(actual,N,5)
        hits,_=trial(exe,N,5,2,3,dest)
        require(hits==actual,"filtered search")
        require(list(map(int,dest.read_text().split()))==vals,"decomposition vs prime-power enumeration")
        require(sha256(dest.read_bytes()).hexdigest()==check_digest,"output digest")
        print("PASS input list by independent squarefree enumeration")
        plain,stats=trial(exe,N,5,1,1,dest)
        require(plain==hits,"unfiltered search")
        expected=sum(max(0,bisect_left(vals,N-x)-i-1) for i,x in enumerate(vals))
        require(stats["pairs"]==expected and stats["differences_probed"]==len(vals)*(len(vals)-1)//2,
                "incomplete unfiltered pairing")
        require(stats["primitive"]==3*len(hits),"multiplicity")
        print("PASS all plain pairs and differences counted")
        extra,_=trial(exe,3*N,5,2,3,dest,N,N)
        require(not extra and list(map(int,dest.read_text().split()))==list5(3*N),"supplement")
        print("PASS no additional triples when the bound applies only to summands")

if __name__=="__main__":
    main(Path(sys.argv[1] if len(sys.argv)>1 else "./census").resolve())
