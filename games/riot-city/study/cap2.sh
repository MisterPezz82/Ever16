cd "$(dirname "$0")/.."
for n in attract die; do o=build/cap/$n; mkdir -p $o; (MODE=$n OUT=$o N=0 timeout 100 mame riotcity -rompath rom -video none -sound none -nothrottle -seconds_to_run 170 -autoboot_script study/cap2.lua -autoboot_delay 0 -snapshot_directory $o -cfg_directory /tmp/c$n -nvram_directory /tmp/n$n >$o/mame.log 2>&1) & done; wait; tail -2 build/cap/*/mame.log | tail -4
