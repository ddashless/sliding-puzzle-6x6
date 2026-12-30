# every state that truly needs more than 88 must be open, itself or as its mirror image (main2 leaves mirror images out)
import sys
f=lambda n:{tuple(sorted(l.split()[1:])+[l.split()[0]]) for l in open(n)}
m=lambda c:c//4+c%4*4
def mir(s): return tuple(sorted('%d:%d'%tuple(m(int(x)) for x in t.split(':')) for t in s[:-1])+[str(m(int(s[-1])))])
o=f(sys.argv[1]); b=f('brute4.txt'); print('open',len(o),'truly above 88:',len(b),'missed (must be 0):',sum(s not in o and mir(s) not in o for s in b))
