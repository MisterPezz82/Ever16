# jump.sh: the version for trying the bosses, ten games at each. Needs a TIMED build made with JUMPS=1 (tools/go.sh TIMED JUMPS)
cd "$(dirname "$0")/.."; for k in 0 1 2 3 4 5 6 7 8 9; do for b in 1 2; do
LIMIT=170 bash tools/play.sh V${b}_$k FRAMES=6000 EVERY=300 AUTO=$((500+k*13)) PLAYON=1 STARTAT=$b DUMPS=1500-6000:300 CART=build/game.bin >build/play/V${b}_$k.txt 2>&1 & done; done; wait
for b in 1 2; do for k in 0 1 2 3 4 5 6 7 8 9; do echo "V${b}_$k $(grep -E 'CRASH|LEAK|ERROR' build/play/V${b}_$k.txt | head -1 | cut -c1-90) $(awk 'NR%600==0{print $3,$5,$7}' build/play/V${b}_$k/frames.txt | tr '\n' ',')"; done; done
