# snd.sh opm|board: build and run the sound tests in the Linux side's own disk
set -e
src=$(cd "$(dirname "$0")/.." && pwd); b=$HOME/s16-$(basename "$src")/snd; mkdir -p $b; cd $b; cp $src/rtl/*.sv $src/rtl/*.hex $src/sim/opm_tb.cpp .; [ -f $src/sim/board_tb.cpp ] && cp $src/sim/board_tb.cpp .
if [ $1 = opm ]; then verilator -cc -O3 -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint --top-module opm opm.sv --exe opm_tb.cpp --Mdir oo --build -j 8 >o.log 2>&1 || { grep -m8 -A3 -i error o.log; exit 1; }
 for s in 0 8 13; do ./oo/Vopm $src/build/snd/$s/log.txt $src/build/snd/$s/opm.raw ${2:-5} ${3:-14} & done; wait; fi
if [ $1 = unit ]; then verilator -cc -O3 -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint --top-module opm opm.sv --exe opm_tb.cpp --Mdir oo --build -j 8 >o.log 2>&1 || { grep -m8 -A3 -i error o.log; exit 1; }
 ./oo/Vopm $src/build/snd/unit/log.txt $src/build/snd/unit/opm.raw 0 12.6 $2; fi
if [ $1 = song ]; then verilator -cc -O3 -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint --top-module opm opm.sv --exe opm_tb.cpp --Mdir oo --build -j 8 >o.log 2>&1 || { grep -m8 -A3 -i error o.log; exit 1; }
 for s in 0upd 8upd 13upd; do ./oo/Vopm $src/build/snd/$s/log.txt $src/build/snd/$s/opm.raw 14 18.5 $2 & done; wait; fi
if [ $1 = board ]; then
 [ -s T80s.v ] || bash $src/tools/z80v.sh $b
 sed -e 's/T80s #(.*) cpu/T80s cpu/' -e 's/output reg \[7:0\] missed);/output reg [7:0] missed,output t_wr,output [7:0] t_a,t_d,output [15:0] t_fm,output [8:0] t_us); assign t_wr=iowr;assign t_a=a[7:0];assign t_d=zo;assign t_fm=fmono_mid;assign t_us=us;/' soundboard.sv >sb.sv
 [ -z "$FIX" ] || { grep -q "{ubusy,7'd0}" sb.sv; sed -i "s/{ubusy,7'd0}/{!ubusy,7'd0}/" sb.sv; }       # FIX=1: the busy bit put right, in this copy only
 verilator -cc -O3 --x-assign fast --x-initial fast --noassert -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint --top-module soundboard sb.sv opm.sv upd7759.sv T80s.v --exe board_tb.cpp --Mdir ob2$FIX --build -j 8 >b.log 2>&1 || { grep -m8 -A3 -i error b.log; exit 1; }
 shift; for x in "$@"; do IFS=, read s skip len <<<"$x"; (time timeout ${LIMIT:-100} ./ob2$FIX/Vsoundboard $src/build/snd/$s/log.txt $src/build/${GAME:-game}.bin $src/build/snd/$s/board_$skip$TAG.raw $len $src/build/snd/$s/mine_$skip$TAG.txt 0 $skip) 2>&1 | grep -vE "user|sys|^$" & done; wait; fi
