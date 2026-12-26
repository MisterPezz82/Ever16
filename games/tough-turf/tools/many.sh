# many.sh "rec ..." [VAR=x...]: replay recordings through the console program, 12 at once
cd "$(dirname "$0")/.."; L="$1"; shift; for r in $L; do bash tools/play.sh $r REC=$r "$@" >build/play_$r.log 2>&1 & while [ $(jobs -r | wc -l) -ge ${JOBS:-7} ]; do wait -n; done; done; wait
for r in $L; do echo "$r $(grep -hE 'ERROR|CRASH|LEAK' build/play_$r.log | head -3) $(tail -1 build/play/$r/frames.txt | cut -d' ' -f4-)"; done
