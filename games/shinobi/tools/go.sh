# go.sh [LIVE]: build the timed version and the game file, stopping at the first error
set -e
MSYS_NO_PATHCONV=1 wsl -e bash -l tools/host.sh ${1:-TIMED}; python tools/build.py | tail -1; echo ${1:-TIMED} >build/kind
