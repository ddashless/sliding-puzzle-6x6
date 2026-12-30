# full366.sh : 6x6 at 366, order 0 4 5 24 30 | 1 2 3 6 12 18, rest from w6.txt. Program: g++ -O3 -march=native -fopenmp -DKK=1024 join366.cpp -o tmp/j366run
# Part h: first-stage values 385 and 386 (30 states), second stage listed from 258 (tmp/6d258, made by stage2.cpp like tmp/6d), lists kept for the end cells 10 and 25 only.
# Parts a: first-stage values 381 to 384, second stage listed from 260. Parts b: 377 to 380, listed from 264. Parts m: 367 to 376, listed from 266, other orders in the same run.
# Parts a and b first write out what the walks of this order leave, then SOLVE treats those states. DONE is written only if nothing is left and all counts agree.
# c368a.txt and c368b.txt are the two lines of c368.txt, one other order each, to save memory in the widest searches.
# Resumable: parts with a DONE line are skipped.
export OMP_STACKSIZE=512M GAIN=0; D=logs/6x6-368; E=logs/6x6-366; T=tmp/w366; mkdir -p $T $E; N=40
go(){ tmp/j366run 6 "" "0 4 5 24 30" $D/6d.log tmp/6e "1 2 3 6 12 18" w6.txt $1 366 $2 $3; }
stop(){ echo "$1: $2"; echo "STOPPED $2" >> $f; exit 1; }
same(){ [ "$1" = "$2" ] && [ -n "$1" ]; }
for s in ${PARTS:-h a b m}; do last=$((N-1)); [ $s = h ] && last=0; for i in $(seq 0 $last); do f=$E/$s$i.log; grep -q "^DONE, left 0" $f 2>/dev/null && continue
 [ $SECONDS -gt ${MAXSEC:-999999} ] && { echo "time is up before $s$i"; exit 0; }
 rm -f $T/*; L=$T/left
 case $s in
  h) ENDS="10 25" ZMIN=1024 HARDMIN=385 go tmp/6d258 0 $L > $f 2>&1 || stop $s$i "main loop failed";;
  a) ZMIN=64 HARDMIN=381 HARDMAX=384 CHUNK=$i/$N go tmp/6d 0 $L > $f 2>&1 || stop $s$i "main loop failed";;
  b) ZMIN=64 HARDMIN=377 HARDMAX=380 CHUNK=$i/$N go tmp/6d264 0 $L > $f 2>&1 || stop $s$i "main loop failed";;
  m) ZMIN=8 HARDMAX=376 CHUNK=$i/$N BEAM="1 1 1" CHAINS=c368.txt go tmp/6d266 40 $L > $f 2>&1 || stop $s$i "main loop failed";;
 esac
 n=$(sed -n 's/^target 366: hard A.*LEFT \([0-9]*\)$/\1/p' $f); same "$n" "$(wc -l < $L)" || stop $s$i "count after main loop"
 if [ $s != m ] && [ $n -gt 0 ]; then
  BEAM="1 1 1" CHAINS=c368.txt SOLVE=$L go tmp/6d266 40 $L.2 >> $f 2>&1 || stop $s$i "solve failed"
  same "$n" "$(sed -n 's/^SOLVE target 366: states read \([0-9]*\),.*/\1/p' $f)" || stop $s$i "count read"
  n=$(sed -n 's/^SOLVE target 366:.*LEFT \([0-9]*\),.*/\1/p' $f); same "$n" "$(wc -l < $L.2)" || stop $s$i "count after solve"; mv $L.2 $L; fi
 for b in "10000 80 10000 c368.txt" "30000 100 30000 c368.txt" "60000 120 60000 c368a.txt" "60000 120 60000 c368b.txt" "200000 120 200000 c368a.txt" "200000 120 200000 c368b.txt"; do [ -s $L ] || break; set -- $b
  echo "== width $1 depth $2 orders $4" >> $f; BEAM="$1 $2 $3" LEFT="$L 1" CHAINS=$4 go tmp/6d266 0 $L.o >> $f 2>&1 || stop $s$i "wide search failed"
  same "$(wc -l < $L)" "$(wc -l < $L.o)" || stop $s$i "count wide search"; awk '$1>366' $L.o > $L; done
 n=$(wc -l < $L); if [ $n = 0 ]; then echo "DONE, left 0" >> $f; else cp $L $E/left-$s$i.txt; echo "NOT CLEARED $n" >> $f; fi
done; done; echo finished
