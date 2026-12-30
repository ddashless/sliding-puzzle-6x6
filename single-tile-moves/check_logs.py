# Checks that the saved logs cover the whole list of cases with nothing left open. It does not repeat the search.
import re,gzip,glob
r=lambda f:open('logs/'+f).read()
rows=lambda f:(gzip.open(f,'rt') if f.endswith('.gz') else open(f)).read().split('\n')
hist={(m[1],m[2]):(int(m[3]),int(m[4]),list(map(int,m[5].split()))) for m in re.finditer(r'^n(\d) walls \S+ goal (\S+) max (\d+) states (\d+): ([\d ]+)$',r('stage-histograms.log'),re.M)}
m,n,h=hist[('6','0,1,2,6,12')]; assert n==sum(h)==1402410240 and max(i for i,x in enumerate(h) if x)==96 and sum(h[71:])==96352673
print('the number of first-stage states matches a separate count')

# main run at 364
t=r('six-main-364.log')
assert 'S1 max 96 (1402410240 states), S2+rest max 294 (13253058000 states)' in t and 'S1 list 96352673 -> 48178351' in t
sl={}
for a,b,o in re.findall(r'^T 364 slice (\d+) (\d+) OPEN (\d+),',t,re.M): assert int(a) not in sl; sl[int(a)]=(int(b),int(o))
x=0
while x in sl: x=sl[x][0]
assert x==48178351 and len(sl)==482
# a run that was stopped leaves the open cases of its unfinished slice in the file, and may cut the last line
files=sorted(glob.glob('logs/open-main-364-*.txt.gz'),key=lambda f:int(re.findall(r'-(\d+)\.txt',f)[0])); full=set(); lines=0
for f in files:
    q=rows(f)[:-1]; assert all(len(l.split())==12 for l in q); lines+=len(q); full|=set(q)
assert lines>=sum(o for _,o in sl.values()) and len(full)==543877
L='logs/leftovers-364/'; W=[set(filter(None,rows(L+f))) for f in ('w1.txt.gz','w2.txt.gz','w3.txt','w4.txt','w5.txt','w6.txt','w7.txt')]
assert W[0]==full
red=lambda s:[tuple(map(int,x)) for x in re.findall(r'^redo: (\d+) positions, .* still OPEN (\d+),',s,re.M)]
for i in range(6):
    assert W[i+1]<=W[i]
    d=red(open(L+'round%d.log'%(i+1)).read()); assert (sum(a for a,_ in d),sum(b for _,b in d))==(len(W[i]),len(W[i+1]))
print('6x6 at 364: 482 slices, open cases',*map(len,W))
# the last 157 at 366
z=open(L+'six-366-last157.log').read(); assert z.count('target 366,')==2 and red(z)==[(157,6),(6,0)]
v=set(filter(None,rows(L+'w7-366.txt'))); assert len(v)==6 and v<=W[6]
print('the last 157 at 366: open 6, then 0')

# separate recheck
tot=back=0; val={'h':1,'a':40,'b':40,'m':40}
for s,k in val.items():
    for i in range(k):
        p=open('recheck/logs/6x6-366/%s%d.log'%(s,i)).read(); assert p.rstrip().endswith('DONE, left 0')
        g=re.search(r'^target 366: hard A states (\d+) \((\d+) after mirror\), complete states carried back (\d+),.* LEFT (\d+)$',p,re.M)
        assert k==1 or 'chunk %d of 40'%i in p
        tot+=int(g[1]); back+=int(g[3]); left=int(g[4])
        q=re.search(r'^SOLVE target 366: states read (\d+),.* LEFT (\d+),',p,re.M)
        if q: assert int(q[1])==left; left=int(q[2])
        for x,y in re.findall(r'^tested (\d+), still above 366: (\d+),',p,re.M): assert int(x)==left; left=int(y)
        assert left==0
e=dict((int(a),int(b)) for a,b in re.findall(r'^value (\d+) states (\d+)',open('recheck/logs/6x6-368/6e.log').read(),re.M))
assert tot==sum(b for a,b in e.items() if a>366)==7064502
print(f'6x6 at 366, separate recheck: {tot:,} first-stage states in 121 parts, {back:,} complete states carried back, 0 left')
