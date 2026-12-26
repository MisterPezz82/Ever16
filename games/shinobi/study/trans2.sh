# trans2.sh PREFIX BUILD: the other changes of scene picture by picture
cd "$(dirname "$0")/.."; B=$2
while read r a b; do echo "$r $a $b"; done <<'L' | xargs -P 3 -L1 bash -c 'tools/play.sh '$1'_$0 REC=$0 GAME='$B' CART=build/'$B'.bin FRAMES=$(($2+3)) EVERY=99999 FA=$1 FB=$2 LIMIT=400 >/dev/null 2>&1'
k1 5350 6100
k3 3050 5000
k4 5900 6100
w41 7200 7800
x1a 2300 2900
demo 1400 3700
s20a 1300 1750
s41a 1150 1400
b2a 1100 1350
w10 7000 7500
s30a 1250 1750
s31a 1150 1400
L
