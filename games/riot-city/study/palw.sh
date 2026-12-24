# arc.sh name [VAR=value...]: the arcade game on MAME
cd "$(dirname "$0")/.."; o=build/arc/$1; shift; rm -rf $o; mkdir -p $o
env OUT=$o "$@" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout ${LIMIT:-100} mame riotcity -rompath rom -video none -sound none -nothrottle -autoboot_script study/palw.lua -autoboot_delay 0 -snapshot_directory $o -cfg_directory /tmp/ca$$ -nvram_directory /tmp/na$$ -skip_gameinfo -noreadconfig >$o/mame.log 2>&1; tail -1 $o/mame.log
