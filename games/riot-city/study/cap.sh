cd "$(dirname "$0")/.."
for n in $(seq 0 17); do o=build/cap/$n; mkdir -p $o; (OUT=$o N=$n timeout 100 mame riotcity -rompath rom -video none -sound none -nothrottle -seconds_to_run 130 -autoboot_script study/cap.lua -autoboot_delay 0 -snapshot_directory $o -cfg_directory /tmp/c$n -nvram_directory /tmp/n$n >$o/mame.log 2>&1) & done; wait
grep -hE 'imm|word' build/cap/3/mame.log; for n in $(seq 0 17); do echo "$n: $(tail -1 build/cap/$n/log.txt) $(cut -d' ' -f3 build/cap/$n/log.txt | sort -n | uniq -c | tr '\n' ' ')"; done
