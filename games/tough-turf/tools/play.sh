# play.sh <name> [VAR=value...]: run the TIMED build on the emulator with the stand-in FPGA
cd "$(dirname "$0")/.."; for v in "$@"; do case $v in CART=*) CART=${v#CART=};; GAME=*) GAME=${v#GAME=};; esac; done      # GAME=name: build/name.bin with build/name.elf
o=build/play/$1; shift; rm -rf $o; mkdir -p $o
sym=$(m68k-linux-gnu-nm build/${GAME:-host}.elf | awk '/stat_|nsat$|[ ]jump$|fit_now$|[ ]sat$/{n=$3; sub("stat_","",n); sub("_","",n); printf "%s=%s ",n,substr($1,5)}')
env IMG=build/${GAME:-game}.bin OUT=$o SYMS="$sym" "$@" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${LIMIT:-55} mame genesis -cart ${CART:-build/${GAME:-game}.bin} -video none -sound none -skip_gameinfo -nothrottle -autoboot_delay 0 -autoboot_script sim/play.lua -snapshot_directory $o -noreadconfig 2>&1 | grep -vE 'ALSA|REDUMP|WARN' | tail -${TAIL:-30}
