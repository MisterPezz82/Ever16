# keeper.sh [keeper.sv]: random traffic against the background keeper
src=$(cd "$(dirname "$0")/.." && pwd); k=$(realpath ${1:-$src/rtl/keeper.sv}); b=$(mktemp -d); cd $b
verilator -cc -O3 --public-flat-rw --noassert -Wno-fatal -Wno-lint --top-module keeper $k --exe $src/sim/keeper_tb.cpp --Mdir obj --build -j 8 >v.log 2>&1 || { grep -m8 -A3 -i error v.log; exit 1; }
for s in 1 2 3 4; do timeout 50 ./obj/Vkeeper $s 150 & done; wait; rm -rf $b
