one(){ SUF=_L$2 SD=$((300+$2*31)) CAPFROM=3000 EVERY=40 bash -l study/caplong.sh 14000 $1; }; export -f one
for s in 1 2; do for i in $(seq 0 14); do echo $i $s; done; done | xargs -P 14 -L1 bash -c 'one $0 $1'
