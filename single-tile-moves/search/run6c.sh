#!/bin/bash
# ./run6c.sh T: 6x6 main run with main2 (mirror images left out), continues after the last finished slice
T=$1; L=logs; G=$L/six-main-$T.log
from=$(grep "^T $T slice" $G 2>/dev/null | tail -1 | awk '{print $5}'); from=${from:-0}
MARG=4 NP=300 NM=10 MAXW=100 BEAMS=30,300 SL=100000 KEEP=$((T-293)) OPEN=$L/open-main-$T-$from.txt timeout ${2:-7050} ./main2 6 - 182 $T $from 0 0,1,2,6,12/3,4,5,18,24,30 >> $G 2>&1
tail -2 $G
