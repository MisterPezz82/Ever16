# rec.sh NAME:VAR=x,VAR=y ...: recordings of the arcade game in MAME, build/rec/NAME
cd "$(dirname "$0")/.."; one(){ n=${1%%:*}; v=${1#*:}; d=build/rec/$n; rm -rf $d; mkdir -p $d
env OUT=$d ${v//,/ } SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${T:-200} mame aliensyn -rompath rom/set -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/rec.lua -autoboot_delay 0 -snapshot_directory $d -cfg_directory /tmp/a$RANDOM$RANDOM -nvram_directory /tmp/b$RANDOM$RANDOM -noreadconfig 2>&1 | head -c 20000 >$d/log; : SAFE_LOG; echo $n $(stat -c %s $d/rec.bin) $(grep GO $d/frames.txt) $(grep -m1 "LUA ERR" $d/log); }; export -f one
printf '%s\n' "$@" | xargs -P 16 -I{} bash -c 'one {}'
