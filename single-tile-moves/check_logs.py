# Checks that the saved logs cover the whole list of cases with nothing left open. It does not repeat the search.
import re,gzip
r=lambda f:open('logs/'+f).read()
hist={(m[1],m[2]):(int(m[3]),int(m[4]),list(map(int,m[5].split()))) for m in re.finditer(r'^n(\d) walls \S+ goal (\S+) max (\d+) states (\d+): ([\d ]+)$',r('stage-histograms.log'),re.M)}
m,n,h=hist[('6','0,1,2,6,12')]; assert n==sum(h)==1402410240 and max(i for i,x in enumerate(h) if x)==96 and sum(h[75:])==35841399
print('the number of first-stage states matches a separate count')
import glob
t=open('logs/six-368.log').read()
assert 'S1 max 96 (1402410240 states), S2+rest max 294 (13253058000 states)' in t
sl={}
for a,b,o,p in re.findall(r'^T 368 slice (\d+) (\d+) OPEN (\d+), so far pairs (\d+)',t,re.M): sl[int(a)]=(int(b),int(o))
x=0
while x in sl: x=sl[x][0]
assert x==35841399 and len(sl)==717 and sum(o for _,o in sl.values())==15116175
left=[1163060,58621,6380,370,176,7,3,0]
prev=15131865
for i,n in enumerate(left,1):
    done=[re.search(r'^redo: (\d+) positions, .* still OPEN (\d+),',open(f).read(),re.M) for f in sorted(glob.glob('logs/redo368/r%d-*.log'%i))]
    assert sum(int(d[1]) for d in done)==prev and sum(int(d[2]) for d in done)==n
    f='logs/redo368/open-after-r%d.txt'%i
    lines=(gzip.open(f+'.gz','rt') if i==1 else open(f)).read().splitlines(); assert len(lines)==n
    prev=n
print('6x6 at 368: 717 slices, 15,116,175 open after the main run, then',*left)
c=open('recheck/logs/6x6-368/chunks.log').read(); u=open('recheck/logs/6x6-368/top.log').read()
C=re.findall(r'^target 368: hard A states (\d+) .* LEFT (\d+)$',c,re.M); assert len(C)==20 and not any(int(x[1]) for x in C)
P=re.split(r'^== top \w+\n',u,flags=re.M)[1:]; assert len(P)==40 and all(p.rstrip().endswith('DONE, left 0') for p in P)
n=sum(int(x[0]) for x in C)+sum(int(re.search(r'^target 368: hard A states (\d+) ',p,re.M)[1]) for p in P); assert n==3313330
for p in P:
    a=[int(re.search(r'^target 368: .* LEFT (\d+)$',p,re.M)[1])]
    for x,y in re.findall(r'^tested (\d+), still above 368: (\d+),',p,re.M): assert int(x)==a[-1]; a.append(int(y))
    assert a[-1]==0
print('6x6 at 368, separate recheck:',f'{n:,} first-stage positions in 60 parts, 0 left')
