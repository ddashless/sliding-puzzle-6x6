# hard368.sh : 6x6 at 368, first-stage values 379 and above (16568 states), program join368top.cpp with KK=12 (j368topS, parts a) and KK=128 (j368topA, the rest; also part a0). Resumable: parts with a DONE line are skipped.
# Parts a0 to a19: values 383 to 386, second-stage states listed from 260 (lookup table from 268). Parts b0 to b19: values 379 to 382, listed from 264. One other order in memory.
# What a part leaves over is then searched with both other orders, first narrow, then wide. DONE is written only if nothing is left and the counts agree.
export OMP_STACKSIZE=256M ZMIN=32 WALKB=12; D=logs/6x6-368
go(){ $P 6 "" "0 4 5 24 30" $D/6d.log tmp/6e "1 2 3 6 12 18" w6.txt $1 368 $2 $3; }
for s in a b; do for i in $(seq 0 19); do f=$D/top-$s$i.log; grep -q DONE $f 2>/dev/null && continue
 L=tmp/top.left; rm -f $L $L.*
 if [ $s = a ]; then ZMIN=12 P=tmp/j368topS HARDMIN=383 TOPMIN=268 CHUNK=$i/20 CHAINS=c368a.txt go tmp/6d 4 $L > $f 2>&1 || { echo "$s$i failed"; exit 1; }
 else P=tmp/j368topA HARDMIN=379 HARDMAX=382 CHUNK=$i/20 CHAINS=c368a.txt go tmp/6d264 4 $L > $f 2>&1 || { echo "$s$i failed"; exit 1; }; fi
 grep -q "^target 368.*LEFT $(wc -l < $L)$" $f || { echo "$s$i count"; exit 1; }
 for b in "200 20 200" "2000 30 2000" "10000 60 10000" "60000 80 60000"; do [ -s $L ] || break
  P=tmp/j368topA BEAM="$b" LEFT="$L 1" CHAINS=c368.txt go tmp/6d266 0 $L.o >> $f 2>&1 || { echo "$s$i failed"; exit 1; }
  [ $(wc -l < $L) = $(wc -l < $L.o) ] || { echo "$s$i count"; exit 1; }
  awk '$1>368' $L.o > $L; done
 n=$(wc -l < $L); if [ $n = 0 ]; then echo "DONE, left 0" >> $f; else cp $L $D/top-left-$s$i.txt; echo "NOT CLEARED $n" >> $f; fi
done; done; echo finished
