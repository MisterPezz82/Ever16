set -eu
cd "$(dirname "$0")/.."; mkdir -p build
m68k-linux-gnu-gcc -m68000 -ffreestanding -nostdlib -no-pie -Wl,--build-id=none -Wl,-T,launcher/launcher.ld launcher/start.S -o build/launcher.elf
m68k-linux-gnu-objcopy -O binary build/launcher.elf build/launcher.bin
python3 - <<'END'
b=bytearray(open('build/launcher.bin','rb').read())
assert b[0x100:0x104]==b'SEGA' and b[0x1f0:0x1f3]==b'JUE' and len(b)<32768 and b[-2:]==bytes(2)
b[-2:]=((-sum(b[1024::2])*256-sum(b[1025::2]))&65535).to_bytes(2,'big')
b.extend(bytes(32768-len(b))); b[0x1a4:0x1a8]=(32767).to_bytes(4,'big')
b[0x18e:0x190]=((sum(b[512::2])*256+sum(b[513::2]))&65535).to_bytes(2,'big')
open('build/app.md','wb').write(b); print('launcher',len(b))
END
