# sheets.sh: the arcade's picture beside ours, in release/pictures (needs the replays of tools/many.sh with EVERY=50)
cd "$(dirname "$0")/.."; P=release/pictures; s(){ python study/sheet.py "$P/$1.png" "${@:2}"; }
s "Stages 1 to 4" "s0:s0:3000:Stage 1" "s0:s0:8250:Stage 1, end" "s1_5:s1_5:5500:Stage 2" "s1_5:s1_5:11650:Stage 2, end" "s2_5:s2_5:5000:Stage 3" "s2_5:s2_5:16500:Stage 3, end" "s3:s3:2000:Stage 4" "s3:s3:8250:Stage 4, end"
s "Stages 5 to 8" "s4_5:s4_5:7600:Stage 5" "s4_5:s4_5:10800:Stage 5, end" "s5:s5:5300:Stage 6" "s5:s5:6900:Stage 6, end" "s6:s6:3000:Stage 7" "s6:s6:5400:Stage 7, boss" "s7:s7:1300:Stage 8" "s7:s7:2000:Stage 8, clear"
s "Title, demo and ending" "demo:demo:200:Title" "demo:demo:1500:Demo" "demo:demo:2000:Ranking" "demo:demo:4550:Title over a stage" "s0:s0:1100:Stage 1 begins" "cont:cont:6000:Ranking after a lost game" "s7:s7:5750:Ending" "s7:s7:7000:Credits" "s7:s7:8050:The end" "cont:cont:4400:Continue"
