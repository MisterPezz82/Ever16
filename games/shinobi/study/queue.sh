# queue.sh PREFIX QLEN "recs": replay with the text queue logged, build/play/PREFIX_rec/queue.txt
cd "$(dirname "$0")/.."; for r in $3; do echo $r; done | xargs -P ${N:-4} -I{} bash tools/play.sh $1_{} REC={} FRAMES=9000 EVERY=99999 LIMIT=1500 QLOG=1 QLEN=$2 GAME=${GAME:-host} ELF=build/${GAME:-host}.elf CART=build/${CARTN:-game}.bin > build/queue_$1.log 2>&1
