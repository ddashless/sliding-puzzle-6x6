#!/bin/bash
# ./close364.sh: merge all leftovers of the 6x6 main run for 364, then beams of growing width; restartable, finished parts are skipped
L=logs; D=logs/leftovers-364; T=364; mkdir -p $D
X=0,1,2,6,12/3,4,5,18,24,30; Y=0,1,2,3,6/4,5,12,18,24,30
# every slice in order without gaps, up to the end
grep "^T $T slice" $L/six-main-$T.log | awk '{if($4!=e){print "GAP at",e,$4;bad=1} e=$5} END{print "slices end at",e; exit bad||e!=48178351}' || exit 1
if [ ! -e $D/w1.ok ]; then
 # a killed run can leave a cut last line; its slice was run again, so dropping it loses nothing
 python3 - $D/w1.txt $L/open-main-$T-*.txt <<'P' || exit 1
import sys
S=set()
for f in sys.argv[2:]:
    a=open(f).read().split('\n')
    if a[-1]: print('dropped cut line in',f,repr(a[-1]))
    for l in a[:-1]:
        assert len(l.split())==12,(f,l)
        S.add(l)
open(sys.argv[1],'w').write(''.join(l+'\n' for l in sorted(S)))
print(len(S),'distinct leftovers')
P
 touch $D/w1.ok; fi
i=1
for r in 300:$Y 3000:$Y 30000:$Y 30000:$X 300000:$Y 300000:$X; do j=$((i+1))
 [ -s $D/w$i.txt ] || { echo "ALL CLOSED before round $i"; exit 0; }
 if [ ! -e $D/w$j.ok ]; then
  mkdir -p $D/r$i; [ -e $D/r$i/split.ok ] || { split -a 3 -l ${PART:-50000} $D/w$i.txt $D/r$i/p && touch $D/r$i/split.ok; }
  for f in $D/r$i/p???; do o=${f/\/p/\/o}; [ -e $o.done ] && continue
   BEAM=${r%%:*} REDO=$f OPEN=$o ./beam 6 - 182 $T 0 0 ${r#*:} > $o.log 2>&1 && grep -q "^redo: $(wc -l < $f) positions" $o.log && touch $o.done || { echo "part $f failed"; exit 1; }
   tail -1 $o.log; done
  cat $D/r$i/o??? > $D/w$j.txt; touch $D/w$j.ok; fi
 echo "round $i width ${r%%:*}: $(wc -l < $D/w$i.txt) in, $(wc -l < $D/w$j.txt) left"
 i=$j; done; [ -s $D/w$i.txt ] || { echo "ALL CLOSED"; exit 0; }; echo "still open: $(wc -l < $D/w$i.txt)"
