# go.sh [LIVE] [JUMPS]: build the timed version and the game file, stopping at the first error
set -e
MSYS_NO_PATHCONV=1 wsl -e bash -l tools/host.sh ${1:-TIMED} $2; python tools/build.py | tail -1; echo ${1:-TIMED} $2 >build/kind
