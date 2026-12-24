# both.sh [rtl folder]: both processors at video memory at once, four runs
src=$(cd "$(dirname "$0")/.." && pwd); r=$(realpath ${1:-$src/rtl}); b=$(mktemp -d); cd $b; cp $src/rtl/fx68k/*.sv $src/rtl/*.mem $src/rtl/*.hex $src/rtl/*.sv $src/sim/board.sv $src/sim/both_tb.cpp .; cp $r/*.sv .; head -c 8388608 /dev/zero | tr '\0' 'f' | fold -w 2 >rom.hex 2>/dev/null
[ -s T80s.v ] || bash $src/tools/z80v.sh $b >/dev/null
sed -i 's/T80s #(.*) cpu/T80s cpu/' soundboard.sv; sed -i "s/if (button\[2:1\]==2.b01) hold_reset<=0;/if (hold_reset==0) hold_reset<=2000;/" top.sv
m68k-linux-gnu-gcc -m68000 -c $src/sim/both.S -o both.o && m68k-linux-gnu-objcopy -O binary both.o both.bin
verilator -cc -O3 --x-assign fast --noassert -CFLAGS "-O3 -march=native" -DEVERBOY_SE -DEVERBOY_STARTUP_RESET -DEVERBOY_BROWSER -Wno-fatal -Wno-lint -Wno-style -Wno-WIDTH -Wno-BLKANDNBLK --top-module board board.sv top.sv arcade68.sv fx68k.sv fx68kAlu.sv uaddrPla.sv keeper.sv soundboard.sv opm.sv upd7759.sv dac.sv T80s.v --exe both_tb.cpp --Mdir obj --build -j 8 >v.log 2>&1 || { grep -m8 -A3 -i error v.log; exit 1; }
for s in 1 2 3 4; do timeout 100 ./obj/Vboard $s & done; wait; rm -rf $b
