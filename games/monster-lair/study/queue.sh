# queue.sh "rec ..." [FRAMES=n]: how full the queue of letters to copy gets in the replays, and in how many pictures it had overflowed
cd "$(dirname "$0")/.."; L=$1; F=${2:-12000}; a(){ m68k-linux-gnu-nm build/final_timed.elf | awk -v n=$1 '$3==n{print substr($1,5)}'; }
t=build/out/queue.lua; (cat sim/play.lua; echo "QM,QF,QA=0,0,0; QN=emu.add_machine_frame_notifier(function() if n<60 then return end local q=(s:read_u16(0xff$(a cq_in))-s:read_u16(0xff$(a cq_out)))&1023; if q>QM then QM=q; QA=n end; if s:read_u8(0xff$(a cq_full))~=0 then QF=QF+1; if QF<4 then print('FULL',n,q) end end; if n%$F==$F-1 then print('QUEUE most',QM,'at',QA,'pictures overflowed',QF) end end)") >$t
sed "s#sim/play.lua#$t#" tools/play.sh >build/out/playq.sh; sed -i 's#dirname "$0")/..#dirname "$0")/../..#' build/out/playq.sh
one(){ echo "$1 $(TAIL=9 LIMIT=1500 GAME=final_timed bash build/out/playq.sh q_$1 REC=$1 FRAMES=$2 EVERY=99999 | grep -E 'QUEUE|FULL|ERR' | tr '\n' ' ')"; }; export -f one
for r in $L; do echo $r; done | xargs -P 6 -I{} bash -c "one {} $F"
