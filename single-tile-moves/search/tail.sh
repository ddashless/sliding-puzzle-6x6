#!/bin/bash
# last few: rotate the splits with many tries until nothing is open
prev=redo/r6/oaa; n=7
for s in 0,1,2,6,12/3,4,5,18,24,30 0,1,2,3,6/4,5,12,18,24,30; do
 for m in 60000000; do mkdir -p redo/r$n; cp $prev redo/r$n/paa; ./redo368.sh redo/r$n $m $s; prev=redo/r$n/oaa; [ -e $prev.done ]||exit 1; [ -s $prev ]||exit 0; n=$((n+1)); done; done
