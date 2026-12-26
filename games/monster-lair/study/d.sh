# d.sh FROM TO ...: the arcade program between two addresses
while [ $# -gt 1 ]; do awk -v a=$((16#$1)) -v b=$((16#$2)) '/^ *[0-9a-f]+:/{x=$1; sub(":","",x); v=strtonum("0x" x); if(v>=a&&v<=b) print substr($0,3,72)}' build/dis.txt; echo ---; shift 2; done
