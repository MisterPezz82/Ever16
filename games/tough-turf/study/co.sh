# co.sh name frames every pads [VAR=x]: one whole-system run of the test version in a folder of its own
cd "$(dirname "$0")/.."; n=$1; f=$2; e=$3; p=$4; shift 4; env CO=co_$n LIMIT=${LIMIT:-3000} GAME=${GAME:-game_jumps} PADS="$p" "$@" bash -l tools/cosim.sh $f $e 1 > build/co_$n.txt 2>&1
