# arcspeed.sh: the last boss (seeds as in sim/boss.sh), the ape and stage 1.1 on the emulated arcade board
cd "$(dirname "$0")/.."; mkdir -p build/speed
one(){ AREA=$2 SPEED=build/speed/$1.txt OUT=build/speed/$1.log SEED=$3 FRAMES=${FR:-10000} SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 280 mame eswatd -rompath build/rom -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/arcspeed.lua -autoboot_delay 0 -cfg_directory /tmp/k$1 -nvram_directory /tmp/kn$1$RANDOM -noreadconfig >build/speed/$1.err 2>&1; }
one A 14 352 & one B 14 369 & one C 14 384 & one E 14 418 & one F 14 435 & one ape 7 345 & one s1 0 338 & wait
