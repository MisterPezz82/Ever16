# cosim.sh FRAMES EVERY scene ...: the game on MAME's Mega Drive with the real FPGA code answering, checked word by word against the script. SOUND=1 runs the sound board too
set -e
src=$(cd "$(dirname "$0")/.." && pwd); b=$HOME/s16-$(basename "$src")/${CO:-co}; mkdir -p $b; cd $b; F=$1; E=$2; shift 2
[ -s T80s.v ] || bash $src/tools/z80v.sh $b
cp $src/rtl/*.sv $src/rtl/fx68k/*.sv $src/rtl/*.mem $src/rtl/*.hex $src/sim/board.sv $src/sim/cosim.cpp .
sed -i 's/T80s #(.*) cpu/T80s cpu/' soundboard.sv; sed -i 's/if (button\[2:1\]==2.b01) hold_reset<=0;/if (hold_reset==0) hold_reset<=2000;/' top.sv
verilator -cc -O3 --x-assign fast --noassert -CFLAGS "-O3 -march=native" ${KILL:+-DKILL} -DEVERBOY_SE -DEVERBOY_STARTUP_RESET -DEVERBOY_BROWSER -Wno-fatal -Wno-lint -Wno-style -Wno-WIDTH -Wno-BLKANDNBLK --top-module board board.sv top.sv arcade68.sv fx68k.sv fx68kAlu.sv uaddrPla.sv keeper.sv soundboard.sv opm.sv upd7759.sv dac.sv T80s.v --exe cosim.cpp --Mdir obj --build -j 4 >v.log 2>&1 || { grep -m8 -A3 -i error v.log; exit 1; }
sym=$(m68k-linux-gnu-nm $src/build/${GAME:-game_timed}.elf | awk '/stat_|nsat$|fit_now$/{n=$3; sub("stat_","",n); sub("_","",n); printf "%s=%s ",n,substr($1,5)}')
for n in "$@"; do ( d=$b/s$n; rm -rf $d; mkdir -p $d/build; cd $d
 python3 - $src/build/${GAME:-game_timed}.bin $n $src/build/app.md <<'P'
import sys
g=bytearray(open(sys.argv[1],'rb').read()); n=int(sys.argv[2])
open('build/game.bin','wb').write(g); import random; d=b'\xff'*0x8000+bytes(g); d+=random.Random(82).randbytes(0x400000-len(d)); open('rom.hex','w').write(d.hex('\n',1)+'\n'); a=open(sys.argv[3],'rb').read(); d=a+d[0x8000:]; open('rom.hex','w').write(d.hex('\n',1)+'\n'); open('build/cart.bin','wb').write(d); open('snd.bin','wb').write(g[0x380000:0x380000+327680]); open('prog.bin','wb').write(g[0x300000:0x340000])
P
 for h in $src/rtl/*.hex $src/rtl/*.mem; do cp $h .; done; mkfifo req rsp; export LAUNCH DMAT GAP; [ -z "$OEHOLD" ] || export OEHOLD; ../obj/Vboard req rsp $SOUND >co.log 2>&1 & c=$!
 cd $d 2>/dev/null; while [ ! -p rsp ]; do sleep .2; done
 env REQ=$d/req RSP=$d/rsp OUT=$d SYMS="$sym" FRAMES=$F EVERY=$E FREE=1 ${PADS:+PADS=$PADS} $([ -z "$PADS" ] && echo AUTO=$n) SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${LIMIT:-100} mame genesis -cart build/$([ -n "$LAUNCH" ] && echo cart || echo game).bin -video none -sound none -skip_gameinfo -nothrottle -autoboot_delay 0 -autoboot_script $src/sim/play.lua -snapshot_directory $d -noreadconfig >mame.log 2>&1; sleep .5; kill $c 2>/dev/null ) & done; wait
for n in "$@"; do echo "== scene $n"; grep -E "LAUNCHED|DIFF|CHECKED|ERROR|CRASH|LEAK|scene" s$n/mame.log | cut -c1-170 | head -${SHOW:-22}; cat s$n/co.log | tail -8; done
