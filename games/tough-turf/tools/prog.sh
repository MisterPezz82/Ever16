# prog.sh: build/prog.bin, the arcade program with tools/mcu.S put behind it
set -e; cd "$(dirname "$0")/.."
m68k-linux-gnu-gcc -m68000 -c tools/mcu.S -o build/mcu.o && m68k-linux-gnu-objcopy -O binary build/mcu.o build/mcu.bin
python3 - <<'P'
b=bytearray(open('build/rgn_maincpu.bin','rb').read()); m=open('build/mcu.bin','rb').read(); assert len(b)==0x40000
assert int.from_bytes(b[0x70:0x74],'big')==0xe7e and set(b[0x38966:])=={255} and len(m)<0x100
b[0x3f000:0x3f000+len(m)]=m; b[0x70:0x74]=(0x3f000).to_bytes(4,'big'); open('build/prog.bin','wb').write(b); print('addition',len(m),m.hex())
P
