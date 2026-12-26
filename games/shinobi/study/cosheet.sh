# cosheet.sh OUT CO FROM TO STEP: pictures of a whole-system run (tools/cosim.sh) copied to build/cosim/CO
d=$HOME/s16-$(basename "$PWD")/$1/s1; mkdir -p build/cosim/$1; rm -f build/cosim/$1/*; cp $d/s*.png $d/frames.txt $d/mame.log build/cosim/$1/; ls build/cosim/$1 | wc -l
