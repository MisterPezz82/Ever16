# areas.sh FRAMES EVERY [first last]: play the 15 stages at the same time with random presses for two players
cd "$(dirname "$0")/.."; for a in $(seq ${3:-0} ${4:-14}); do LIMIT=170 bash tools/play.sh a$a FRAMES=$1 EVERY=$2 AUTO=$((a+${SD:-0})) AREA=$a CART=build/game.bin >build/play/a$a.txt 2>&1 & done; wait
for a in $(seq ${3:-0} ${4:-14}); do echo "$a $(grep -vE 'Warn|Average' build/play/a$a.txt | cut -c1-260 | head -${SHOW:-3})"; done
