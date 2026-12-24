set -eu
cd "$(dirname "$0")/.."; mkdir -p build
f=${1:-LIVE}
m68k-linux-gnu-gcc -m68000 -D$f ${2:+-D$2} -O2 -g -Wall -Wno-unused -ffreestanding -fno-pic -fno-pie -fno-builtin -fomit-frame-pointer -nostdlib -no-pie -Wl,--build-id=none -Wl,--no-warn-rwx-segments -Wl,-z,noexecstack -Wl,-T,host/game.ld host/crt.S host/game.c -lgcc -o build/host.elf
m68k-linux-gnu-objcopy -O binary build/host.elf build/host.bin
m68k-linux-gnu-objcopy -O binary --only-section=.fills --set-section-flags .fills=alloc build/host.elf build/fills.bin     # where the arcade's own instructions go
m68k-linux-gnu-size build/host.elf
# the library's dividing routines are for a newer processor and crash here
if m68k-linux-gnu-nm build/host.elf | grep -E " __u?(div|mod)"; then echo "ERROR: divides through the library"; rm build/host.elf; exit 1; fi
