# dis.sh from to : show code without padding
awk -v a=$((16#$1)) -v b=$((16#$2)) 'function h(s,i,v){v=0;for(i=1;i<=length(s);i++)v=v*16+index("0123456789abcdef",substr(s,i,1))-1;return v} /^ *[0-9a-f]+:/{split($1,q,":");x=h(q[1]);if(x>=a&&x<b&&!/4e71/){sub(/^ +/,"");print}}' "$(dirname "$0")/../build/prog.dis" | sed 's/\t/ /g;s/  */ /g'
