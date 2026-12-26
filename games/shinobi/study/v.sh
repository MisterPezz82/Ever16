# v.sh PREFIX: build and run the changes of scene
cd "$(dirname "$0")/.."; rm -f build/game.bin; bash tools/go.sh TIMED 2>&1 | grep "rror\|tables\|overfl\|warn"; [ -s build/game.bin ] || exit 1
wsl -e bash -lc "m68k-linux-gnu-nm $(wsl wslpath "$(cygpath -m "$PWD")")/build/host.elf | sort | grep ' [bB] ' | tail -1"
MSYS_NO_PATHCONV=1 wsl -e bash -l study/trans.sh $1; tail -qn1 build/play/$1_*/frames.txt | cut -c1-110
