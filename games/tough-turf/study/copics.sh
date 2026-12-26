# copics.sh name ...: contact sheet of a whole-system run, build/co_NAME.png
cd "$(dirname "$0")/.."; for n in "$@"; do d=$HOME/s16-tough-turf/co_$n/s1; [ $n = co ] && d=$HOME/s16-tough-turf/co/s1; rm -rf build/copic_$n; mkdir -p build/copic_$n; cp $d/s0*.png build/copic_$n/; tail -n 1 $d/frames.txt | cut -c1-160; done
