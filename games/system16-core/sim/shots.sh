# shots.sh "weapon dx dy dir" ...: sim/shots_tb.cpp, several at once
set -e; cd "$(dirname "$0")/.."; s=$PWD; b=$HOME/arcs; mkdir -p $b; cp rtl/arcade68.sv rtl/fx68k/*.sv rtl/*.mem sim/shots_tb.cpp $b/; mkdir -p $b/build; cp build/prog.bin $b/build/; cd $b
[ -n "$NOB" ] || verilator -cc -O3 --x-assign fast --noassert -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint -Wno-style -Wno-WIDTH -Wno-BLKANDNBLK --top-module arcade68 arcade68.sv fx68k.sv fx68kAlu.sv uaddrPla.sv --exe shots_tb.cpp --Mdir obj --build -j 8 >v.log 2>&1 || { grep -A3 "rror" v.log | head -30; exit 1; }
printf '%s\n' "$@" | xargs -P 10 -I{} bash -c "./obj/Varcade68 {} ${F:-2900}"
