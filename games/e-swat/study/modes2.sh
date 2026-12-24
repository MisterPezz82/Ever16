one(){ A=${1#*/}; M=${1%/*}; SUF=_m$M CAPFROM=1200 EVERY=12 QUIET=1 POKE=1200:$M bash -l study/cap.sh $2 "$A"; }; export -f one
printf '%s\n' "20/1 2200" "20/2 2200" "28/12 2000" "20/12 2200" "20/6 2200" "20/9 2200" "48/0 1300" | xargs -P 13 -L1 bash -c 'one $0 $1'
