# rec.sh NAME:VAR=x,VAR=y ...: recordings of the arcade game in MAME, build/rec/NAME (LUA= another script)
cd "$(dirname "$0")/.."; one(){ n=${1%%:*}; v=${1#*:}; d=build/rec/$n; rm -rf $d; mkdir -p $d; c=$(mktemp -d /tmp/tough-turf.XXXXXX)
env OUT=$d ${v//,/ } SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${T:-400} mame tturfu -rompath rom/set -video none -sound none -nothrottle -skip_gameinfo -autoboot_script ${LUA:-study/rec.lua} -autoboot_delay 0 -snapshot_directory $d -cfg_directory $c -nvram_directory $c -noreadconfig 2>&1 | grep -v ALSA | head -c 20000 >$d/log; rm -rf $c; echo $n $(stat -c %s $d/rec.bin 2>/dev/null) $(tail -1 $d/frames.txt) $(grep -m1 -i "error" $d/log); }; export -f one
printf '%s\n' "$@" | xargs -P 7 -I{} bash -c 'one {}'
