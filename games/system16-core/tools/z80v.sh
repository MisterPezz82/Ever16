# z80v.sh OUTDIR: convert the VHDL Z80 to Verilog for simulation (the FPGA build uses the VHDL itself)
set -e
src=$(cd "$(dirname "$0")/.." && pwd); mkdir -p $1/gh; cp $src/rtl/t80/*.vhd $1/gh/; cd $1/gh
sed -i 's/ioq and x"7"/ioq and "000000111"/; s/alu : entity/alu_unit : entity/; s/Regs : entity/reg_unit : entity/; s/mcode : entity/mc_unit : entity/' T80.vhd
ghdl -a --std=08 -fsynopsys -frelaxed T80_ALU.vhd T80_MCode.vhd T80_Reg.vhd T80.vhd T80s.vhd 2>/dev/null
ghdl --synth --std=08 -fsynopsys -frelaxed -gMode=0 -gT2Write=1 -gIOWait=1 --out=verilog --no-formal T80s >z.v
sed -E 's/\bdo\b/do_o/g; s/\bpriority\b/prio/g; s/u0_\\reg /u0_regs /g' z.v >../T80s.v
