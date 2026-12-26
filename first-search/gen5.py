# enumerate 5-full numbers <= B as products b5^5 b6^6 b7^7 b8^8 b9^9 (covers all 5-full; e=5q+s -> (q-1)*5+(5+s))
import sys
B=int(float(sys.argv[1]))
out=set()
def rec(i,cur):
    if i==10:
        out.add(cur); return
    b=1
    while True:
        v=cur*b**i
        if v>B: break
        rec(i+1,v)
        b+=1
rec(5,1)
L=sorted(out)
print(len(L),file=sys.stderr)
open(sys.argv[2],'w').write('\n'.join(map(str,L))+'\n')
