# extract.sh SET: the ROM set's memories into build/
cd "$(dirname "$0")/.."; mkdir -p build; t=$(mktemp -d); SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 55 mame $1 -rompath rom -video none -sound none -nothrottle -skip_gameinfo -autoboot_delay 0 -autoboot_script tools/extract.lua -noreadconfig -cfg_directory $t -nvram_directory $t 2>&1 | grep -E 'REGION|SPACE|rror|NOT'; rm -rf $t
