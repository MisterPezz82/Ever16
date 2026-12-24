# meas.sh name range [VAR=...]: build, run with profiler, report
set -e
n=$1; r=$2; shift 2
bash tools/go.sh; wsl -e m68k-linux-gnu-nm build/host.elf | sort > build/allsyms.txt
wsl -e bash tools/play.sh $n FRAMES=$((${r#*-}+100)) EVERY=240 PROF=$r "$@" </dev/null; python tools/marks.py build/play/$n $r; python tools/prof.py build/play/$n
