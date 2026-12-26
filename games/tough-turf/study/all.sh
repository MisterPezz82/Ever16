# all.sh: every recording the colours and tests are made from. PATCH=1: with the addition for the FPGA (tools/mcu.S), PATCH=0 with the board's own 8751
cd "$(dirname "$0")/.."; P=${PATCH:-1}; L=()
for i in 0 3 5 6 7; do L+=("s$i:STAGE=$i,FRAMES=16000,SNAP=200,PATCH=$P"); done
for i in 1 2 4; do for s in 5 6; do L+=("s${i}_$s:STAGE=$i,FRAMES=20000,SNAP=200,SEED=$s,PATCH=$P"); done; done
L+=("m0:STAGE=0,FRAMES=14000,SNAP=100,MORTAL=1,WEAK=0,SEED=7,PATCH=$P" "m3:STAGE=3,FRAMES=14000,SNAP=100,MORTAL=1,WEAK=0,SEED=8,CONT=1,PATCH=$P" "m5:STAGE=5,FRAMES=9000,SNAP=100,MORTAL=1,WEAK=0,SEED=3,ONE=1,PATCH=$P" "demo:DEMO=1,FRAMES=12000,SNAP=100,PATCH=$P" "o7:STAGE=7,FRAMES=9000,ONE=1,SEED=11,SNAP=100,PATCH=$P")
bash study/rec.sh "${L[@]}"
