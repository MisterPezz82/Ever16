run(){ mkdir -p build/cmp; OUT=build/cmp/$2.$1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 45 mame $1 -rompath $3 -video none -sound none -nothrottle -skip_gameinfo -autoboot_script study/cmp.lua -autoboot_delay 0 -cfg_directory /tmp/k$1$2 -nvram_directory /tmp/kn$1$2$RANDOM -noreadconfig >build/cmp/$2.$1.log 2>&1; }
export FRAMES=${FRAMES:-6000}
for s in 1 2 3; do SEED=$s run eswat s$s rom & SEED=$s run eswatd s$s build/rom & done; DEMO=1 run eswat demo rom & DEMO=1 run eswatd demo build/rom & wait
for s in s1 s2 s3 demo; do echo $s $(wc -l <build/cmp/$s.eswat) $(cmp build/cmp/$s.eswat build/cmp/$s.eswatd | head -1); tail -1 build/cmp/$s.eswat; tail -1 build/cmp/$s.eswatd; done
