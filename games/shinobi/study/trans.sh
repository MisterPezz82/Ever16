# trans.sh PREFIX [BUILD]: the changes of scene picture by picture: build/play/PREFIX_rec
cd "$(dirname "$0")/.."; B=${2:-game}; export GAME=$([ $B = game ] && echo host || echo $B)
while read r a b; do echo "$r $a $b"; done <<'L' | xargs -P 3 -L1 bash -c 'tools/play.sh '$1'_$0 REC=$0 GAME='$GAME' CART=build/'$B'.bin FRAMES=$(($2+3)) EVERY=99999 FA=$1 FB=$2 LIMIT=300 >/dev/null 2>&1'
kill1 370 3500
k0 1040 4420
end 2430 2920
w00 5670 5790
L
