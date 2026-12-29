# cut.py prefix newprefix least : same .bit table, .top reduced to values >= least
import sys,os,numpy as np
a,b,t=sys.argv[1],sys.argv[2],int(sys.argv[3])
if os.path.lexists(b+".bit"): os.remove(b+".bit")
os.symlink(a+".bit",b+".bit"); x=np.memmap(a+".top",dtype=np.uint64,mode="r"); n=0
with open(b+".top","wb") as f:
    for i in range(0,len(x),1<<25):
        y=np.asarray(x[i:i+(1<<25)]); y=y[(y&np.uint64(1023))>=t]; y.tofile(f); n+=len(y)
print(n)
