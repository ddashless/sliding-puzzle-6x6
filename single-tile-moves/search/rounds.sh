#!/bin/bash
# later rounds: each takes what the round before left open
i=1; cp redo/r1/left.txt redo/r1/oaa.all
prev=redo/r1/oaa.all
for r in "2 20000 0,1,2,3,6/4,5,12,18,24,30" "3 100000 0,1,2,6,12/3,4,5,18,24,30" "4 300000 0,1,2,3,6/4,5,12,18,24,30" "5 1000000 0,1,2,6,12/3,4,5,18,24,30" "6 3000000 0,1,2,3,6/4,5,12,18,24,30"; do set -- $r
 mkdir -p redo/r$1; cp $prev redo/r$1/paa; ./redo368.sh redo/r$1 $2 $3; prev=redo/r$1/oaa
 [ -e $prev.done ] || exit 1; [ -s $prev ] || break; done
