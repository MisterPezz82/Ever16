cd "$(dirname "$0")/.."; for n in 3 4 8 12 16; do bash tools/play.sh q$n CART=build/scene/$n.bin FRAMES=3500 EVERY=9999 AUTO=$n PROF=2400-3400 >/dev/null 2>&1 & done; wait
