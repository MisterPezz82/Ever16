# car.sh TAG SEED: the start of each stage with the police car, two players
cd "$(dirname "$0")/.."; for a in 0 1 2 6 7 8 9 11 12; do LIMIT=60 bash tools/play.sh $1$a FRAMES=1250 EVERY=100000 AUTO=$2 AREA=$a PLAYON=1 DUMPS=490-1250:8 CART=build/game.bin >build/play/$1$a.txt 2>&1 & done; wait; grep -hE "CRASH|LEAK|ERROR" build/play/$1*.txt | cut -c1-200
