# dis.sh FROM TO: a stretch of the arcade program, without the code words
awk -v a=$1 -v b=$2 'BEGIN{a=strtonum("0x" a);b=strtonum("0x" b)} /^ *[0-9a-f]+:/{split($1,q,":");v=strtonum("0x" q[1]); if(v>=a&&v<b){sub(/^ */,""); sub(/\t[0-9a-f ]+\t/," "); print}}' "$(dirname "$0")/../build/prog.dis"
