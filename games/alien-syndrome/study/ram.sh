# ram.sh, as shots.sh, for study/ram.lua
cd "$(dirname "$0")/.."; one(){ n=${1%%:*}; v=${1#*:}; d=build/shots/$n; rm -rf $d; mkdir -p $d
env OUT=$d ${v//,/ } SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 100 mame aliensyn -rompath rom/set -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/ram.lua -autoboot_delay 0 -snapshot_directory $d -cfg_directory /tmp/a$RANDOM$RANDOM -nvram_directory /tmp/b$RANDOM$RANDOM -noreadconfig 2>&1 | head -c 5000 >$d/log; echo $n $(grep -m1 "LUA ERR" $d/log); }; export -f one
printf '%s\n' "$@" | xargs -P 12 -I{} bash -c 'one {}'
