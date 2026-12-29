# ./run6b.sh T from: like run6.sh, but gives up early on hard combinations and leaves them to the second split
L=logs
SL=50000 KEEP=$(($1-293)) NP=2000 NM=40 MAXW=600 OPEN=$L/open6-$1-$2.txt timeout 7050 ./pair2 6 - 182 $1 $2 0 0,1,2,6,12/3,4,5,18,24,30 >> $L/six-$1.log 2>&1
grep slice $L/six-$1.log | tail -1
