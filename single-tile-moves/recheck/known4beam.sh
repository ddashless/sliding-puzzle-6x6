# known4beam.sh : after known4.sh has made tmp/t4, test the SOLVE and wide-search modes of join366.cpp at target 76 on the 4x4 sliding puzzle
T=tmp/t4; J=${J:-tmp/j366run}; t=76
go(){ $J 4 "" "0 1 4" $T/b.log $T/a "2 8" $T/w.txt $T/b $t 2 $1; }
unset BEAM; CHAINS=$T/ch.txt go $T/left.txt 2>&1 | tail -1 | cut -c1-300; python3 known4.py "0 1 4 2 8" $t; cp $T/left.txt $T/all.txt
# sample: every listed state whose exact value (or its mirror's, the same) is above 76, plus 4000 others
python3 - <<'P'
import random,numpy as np
ts=[0,1,4,2,8];base=int(np.fromfile('tmp/t4/truth.byte',dtype=np.int32,count=1)[0]);Y=np.memmap('tmp/t4/truth.byte',dtype=np.uint8,mode='r',offset=4)
hi=[];lo=[]
for l in open('tmp/t4/all.txt'):
    v,b,*p=map(int,l.split());x=0
    for q in p:x=x*16+q
    (hi if int(Y[x*16+b])+base>76 else lo).append(l)
random.seed(1);print("sample: true exceptions",len(hi),"others",min(4000,len(lo)))
open('tmp/t4/sample.txt','w').writelines(hi+random.sample(lo,min(4000,len(lo))))
P
echo "== SOLVE mode"; BEAM="1 1 1" CHAINS=$T/ch.txt SOLVE=$T/sample.txt go $T/left.txt 2>&1 | tail -1 | cut -c1-300; python3 known4.py "0 1 4 2 8" $t
cp $T/left.txt $T/s.txt
for b in "1000 60 1000" "10000 80 10000"; do echo "== wide search $b"; BEAM="$b" LEFT="$T/s.txt 1" CHAINS=$T/ch.txt go $T/left.txt 2>&1 | grep -E "tested|results"; python3 known4.py "0 1 4 2 8" $t; done
