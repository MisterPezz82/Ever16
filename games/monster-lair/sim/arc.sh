# [MAP="six settings in hex, as A_MAP in host/game.c"] arc.sh FRAMES dump ...: the arcade side alone in simulation. Dumps go to build/arc, tools/arcview.py draws them
set -e; cd "$(dirname "$0")/.."; s=$PWD; b=$HOME/s16-$(basename "$s")/arc; mkdir -p $b build/arc; cp rtl/arcade68.sv rtl/fx68k/*.sv rtl/*.mem sim/arc_tb.cpp $b/; cd $b
verilator -cc -O3 --x-assign fast --noassert -CFLAGS "-O3 -march=native" -Wno-fatal -Wno-lint -Wno-style -Wno-WIDTH -Wno-BLKANDNBLK --top-module arcade68 arcade68.sv fx68k.sv fx68kAlu.sv uaddrPla.sv --exe arc_tb.cpp --Mdir obj --build -j 3 >v.log 2>&1 || { grep -A3 "%Error" v.log | head -30; exit 1; }
cd $s; cp rtl/*.mem .; time $b/obj/Varcade68 $1 build/arc ${@:2}; rm -f microrom.mem nanorom.mem
