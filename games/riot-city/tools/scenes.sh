# scenes.sh FRAMES: every scene, six at a time
cd "$(dirname "$0")/.."
python3 - <<'P'
import os
d=bytearray(open('build/game.bin','rb').read()); os.makedirs('build/scene',exist_ok=True)
for n in range(18): d[0x2424:0x2426]=bytes([0,n]); open('build/scene/%d.bin'%n,'wb').write(d)
P
seq 0 17 | xargs -P 6 -I{} sh -c 'bash tools/play.sh s{} CART=build/scene/{}.bin FRAMES='${1:-3600}' EVERY='${2:-400}' AUTO={} > build/s{}.txt 2>&1'
for n in $(seq 0 17); do echo "$n: $(grep -hE 'scene|CRASH|LEAK|ERROR' build/s$n.txt | cut -c1-150 | sort | uniq | head -5 | tr '\n' '|')"; done
