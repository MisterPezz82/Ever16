# boss.sh: the last boss, four games, and the ape: speed only, half a minute. PROF as in play.sh
cd "$(dirname "$0")/.."; for k in 345 351 362 377; do LIMIT=170 bash tools/play.sh B$k FRAMES=12000 EVERY=200000 AUTO=$k AREA=14 PLAYON=1 DUMPS=1500-12000:97 CART=build/game.bin ${X:-} >build/play/B$k.txt 2>&1 & done
LIMIT=170 bash tools/play.sh B7 FRAMES=12000 EVERY=200000 AUTO=338 AREA=7 PLAYON=1 DUMPS=1500-12000:97 CART=build/game.bin ${X:-} >build/play/B7.txt 2>&1 & wait
for d in B345 B351 B362 B377 B7; do echo "$d $(grep -E 'CRASH|LEAK|ERROR|mode' build/play/$d.txt | cut -c1-220 | tail -3)"
awk '$1>=8000{if($2==10)w++; if($2==2)d++; if($1>m)m=$1} END{printf "   game steps %.3f a frame, drawn %.3f\n",w/(m-7999),d/(m-7999)}' build/play/$d/marks.txt; done
