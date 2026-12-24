# quick.sh: the last boss, the ape and a few stages, half a minute
cd "$(dirname "$0")/.."; while read d a k f; do LIMIT=170 bash tools/play.sh $d FRAMES=$f EVERY=200000 AUTO=$k AREA=$a PLAYON=1 DUMPS=1500-$f:97 CART=build/game.bin ${X:-} >build/play/$d.txt 2>&1 & done <<L
Q14 14 345 12000
Q7 7 338 12000
Q6 6 337 6000
Q0 0 331 6000
Q5 5 336 6000
Q13 13 344 9000
L
wait; for d in Q14 Q7 Q6 Q0 Q5 Q13; do echo "$d $(grep -E 'CRASH|LEAK|ERROR|mode' build/play/$d.txt | cut -c1-220 | tail -3)"; done
