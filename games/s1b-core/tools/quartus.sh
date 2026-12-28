set -eu
root=/opt/everboy-tools
exec 9>/tmp/s16-quartus.lock; flock 9        # one build at a time
proj=$(mktemp -d "$root/s16.XXXXXX")
cp -r rtl fpga "$proj/"; cp rtl/*.hex "$proj/fpga/"
mkdir -p "$proj/build/quartus-se"
echo "$proj" >build/fit-path
rc=0
proot -R "$root/rootfs" -b "$proj:/build" -w /build/fpga /bin/bash -c 'export QUARTUS_ROOTDIR=/opt/intelFPGA/quartus QUARTUS_64BIT=1; /opt/intelFPGA/quartus/bin/quartus_sh --64bit --flow compile mega-pro' >build/fit.log 2>&1 || rc=$?
mkdir -p build/quartus-se
cp "$proj"/build/quartus-se/mega-pro.* build/quartus-se/
tail -5 build/fit.log
exit "$rc"
