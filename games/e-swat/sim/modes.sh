# modes.sh: game over, plans, badge, file, stage start, end, demo and ending screens, a mortal game to its end, all at once
cd "$(dirname "$0")/.."; one(){ LIMIT=170 bash tools/play.sh $1 EVERY=20000 CART=build/game.bin "${@:2}" >build/play/$1.txt 2>&1; }
while read m a f; do one m${m}_$a POKE=1200:$m AREA=$a AUTO=$((m+a)) FRAMES=$f DUMPS=1210-$f:19 & done <<L
4 0 2300
12 0 2300
16 0 2300
20 3 2300
24 0 2300
24 9 2300
36 4 2300
48 14 5000
28 6 2000
0 0 2600
L
one mortal AUTO=3 AREA=0 MORTAL=1 FRAMES=7000 DUMPS=900-7000:97 & one attract FRAMES=6000 DUMPS=300-6000:83 &
wait; for d in m4_0 m12_0 m16_0 m20_3 m24_0 m24_9 m36_4 m48_14 m28_6 m0_0 mortal attract; do echo "$d $(grep -E 'CRASH|LEAK|ERROR|mode' build/play/$d.txt | cut -c1-210|tail -3)"; done
