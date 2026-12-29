# full368.sh : 6x6 at 368, order 0 4 5 24 30 | 1 2 3 6 12 18, first-stage values 369 to 378, 20 chunks; finished chunks are skipped
export OMP_STACKSIZE=256M
for i in $(seq 0 19); do f=logs/6x6-368/chunk$i.log; grep -q LEFT $f 2>/dev/null && continue
HARDMAX=378 CHUNK=$i/20 BEAM="1 1 1" CHAINS=c368.txt tmp/j368run 6 "" "0 4 5 24 30" logs/6x6-368/6d.log tmp/6e "1 2 3 6 12 18" w6.txt tmp/6d266 368 6 logs/6x6-368/left$i.txt > $f 2>&1; done
