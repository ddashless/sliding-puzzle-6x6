#!/bin/bash
# ./redo368.sh dir tries split: solve every part-file dir/p?? again with the given split; leftovers in dir/o??
# finished parts are skipped, so it can be restarted
for f in $1/p??; do o=$(dirname $f)/o${f: -2}; [ -e $o.done ] && continue
 REDO=$f OPEN=$o MAXW=$2 ./pair2 6 - 182 368 0 0 $3 > $o.log 2>&1 && grep -q "^redo: $(wc -l < $f) positions" $o.log && touch $o.done
 tail -1 $o.log; done
