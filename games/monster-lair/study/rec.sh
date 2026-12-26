# rec.sh NAME:VAR=x,VAR=y ...: recordings of the arcade game in MAME, build/rec/NAME
cd "$(dirname "$0")/.."; one(){ n=${1%%:*}; v=${1#*:}; d=build/rec/$n; rm -rf $d; mkdir -p $d; t=$(mktemp -d /tmp/monster-lairXXXXXX)
env OUT=$d ${v//,/ } SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${T:-600} mame wb33 -rompath rom -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/rec.lua -autoboot_delay 0 -snapshot_directory $d -cfg_directory $t -nvram_directory $t -noreadconfig 2>&1 | head -c 20000 >$d/log; rm -rf $t; echo $n $(stat -c %s $d/rec.bin) $(grep -E 'GO|END' $d/frames.txt) $(grep -m1 "LUA ERR\|rror" $d/log); }; export -f one
printf '%s\n' "$@" | xargs -P ${P:-6} -I{} bash -c 'one {}'
