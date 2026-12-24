cd "$(dirname "$0")/.."; for n in 3 4 8 12 16 1; do bash tools/play.sh g$n CART=build/scene/$n.bin FRAMES=3000 EVERY=9999 AUTO=$n PAGES=1 >/dev/null 2>&1 & done; wait
