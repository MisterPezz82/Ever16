# cmp.sh: tools/mcu.S against the board's own 8751 in MAME, every stage with the same buttons (study/fixed.lua). Stage 6 begins one frame later, so its buttons do too
cd "$(dirname "$0")/.."; export LUA=study/fixed.lua; S=FRAMES=12000,SNAP=20000,WEAK=0; L=()
for i in 0 1 2 3 4 5 6 7; do h=0; [ $i = 5 ] && h=1; L+=(f${i}_0:STAGE=$i,$S,PATCH=0 f${i}_1:STAGE=$i,$S,PATCH=1,SHIFT=$h); done
bash study/rec.sh "${L[@]}"
# then: python study/shift.py build/rec/f0_0 build/rec/f0_1 0, and 1 for stage index 5
