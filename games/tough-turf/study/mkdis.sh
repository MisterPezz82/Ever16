# mkdis.sh: the arcade program taken apart, build/dis.txt (tools for it: d.sh)
cd "$(dirname "$0")/.."; m68k-linux-gnu-objdump -D -b binary -m m68k:68000 --adjust-vma=0 build/prog.bin >build/dis.txt; wc -l build/dis.txt
