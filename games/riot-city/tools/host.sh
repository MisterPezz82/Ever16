set -eu
cd "$(dirname "$0")/.."; mkdir -p build
f=${1:-LIVE}
m68k-linux-gnu-gcc -m68000 -D$f -O2 -Wall -Wno-unused -ffreestanding -fno-pic -fno-pie -fno-builtin -fomit-frame-pointer -nostdlib -no-pie -Wl,--build-id=none -Wl,--no-warnings -Wl,-z,noexecstack -Wl,-T,host/game.ld host/crt.S host/game.c -lgcc -o build/host.elf
m68k-linux-gnu-objcopy -O binary build/host.elf build/host.bin
m68k-linux-gnu-objcopy -O binary --only-section=.fills --set-section-flags .fills=alloc build/host.elf build/fills.bin     # where the arcade's own instructions go
m68k-linux-gnu-size build/host.elf
