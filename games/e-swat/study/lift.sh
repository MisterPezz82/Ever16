one(){ SUF=_l$1 SD=$((200+$1*17)) CAPFROM=5000 EVERY=20 bash -l study/caplong.sh 16000 5; }; export -f one; seq 1 10 | xargs -P 10 -I{} bash -c 'one {}'
for i in 1 2 3 4 5 6 7 8 9 10; do echo $i $(awk '{print $6,$8}' build/cap/5_l$i.log | sort -k2n | tail -1); done
