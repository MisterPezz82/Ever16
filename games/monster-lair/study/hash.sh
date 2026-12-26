# hash.sh SEED ...: real wb33 against the merged program, random play
cd "$(dirname "$0")/.."; for k in "$@"; do for v in "wb33 NAME=real$k" "wb32d NAME=merged$k MERGED=1"; do T=1500 bash study/lua.sh study/hash.lua ${v} SEED=$k FRAMES=${FRAMES:-6000} NOSNAP=1 >/dev/null & done; done; wait
