# jump.sh NAME:VAR=x ...: study/jump.lua in MAME, build/jump/NAME
cd "$(dirname "$0")/.."; one(){ n=${1%%:*}; v=${1#*:}; d=build/jump/$n; rm -rf $d; mkdir -p $d
env OUT=$d ${v//,/ } SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${T:-200} mame shinobi5 -rompath rom -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/jump.lua -autoboot_delay 0 -snapshot_directory $d -cfg_directory /tmp/a$RANDOM$RANDOM -nvram_directory /tmp/b$RANDOM$RANDOM -noreadconfig 2>&1 | head -c 20000 >$d/log; : SAFE_LOG; echo $n $(tail -1 $d/jump.txt) $(grep -m1 "LUA ERR\|rror" $d/log); }; export -f one
printf '%s\n' "$@" | xargs -P 7 -I{} bash -c 'one {}'
