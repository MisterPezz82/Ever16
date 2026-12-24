// study/shots.lua on the FPGA's own 68000: the first boss, shots fired at the part that can be hit. args: weapon dx dy dir(0 up 1 down 2 left 3 right) frames
#include "Varcade68.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
typedef unsigned short u16; static u16 br[1<<18]; static u16 vm[1<<19];
static u16&W(int a){return br[0x38000+((a&0x3fff)>>1)];}
static int b(int a){return a&1?W(a)&255:W(a)>>8;} static void wb(int a,int v){u16&m=W(a); m=a&1?(m&0xff00)|(v&255):(m&255)|(v&255)<<8;}
int main(int c,char**v){ int wp=atoi(v[1]),dx=atoi(v[2]),dy=atoi(v[3]),dir=atoi(v[4]),frames=atoi(v[5]);
 FILE*f=fopen("build/prog.bin","rb"); for(int i=0;i<0x18000;i++){int h=fgetc(f),l=fgetc(f);br[i]=h<<8|l;} fclose(f);
 br[0x2fee0>>1]=0x44fc;br[0x2fee2>>1]=0;br[0x2fee4>>1]=0x4e75; for(int a:{0xe750,0xf7a2,0xf84a}){br[a>>1]=0x4eb9;br[(a+2)>>1]=2;br[(a+4)>>1]=0xfee0;}
 static const u16 H[5][4]={{0x81c8,0x81c8,0x81c8,0x81c8},{0x8600,0x862c,0x8600,0x869c},{0x8968,0x8968,0x8968,0x8968},{0x7fde,0x7fde,0x7fde,0x7fde},{0x7e86,0x7e86,0x7e86,0x7e86}}; static const int D[4]={0x20,0x10,0x80,0x40};
 auto*t=new Varcade68; long n=0; const long PF=832640; int fr=0,wait=0; unsigned char pad[8]={0xff,0xff,0xff,0xff,0xfd,0xff,0xff,0xff}; int fired=0,took=0,harm=0,was[8]={0},cnt[8]={0};
 auto tick=[&]{ t->clk=0;t->eval(); t->rq=br[t->ra];
   if(t->rwe){ u16&m=br[t->ra]; if(t->rbe&2)m=(m&255)|(t->rd&0xff00); if(t->rbe&1)m=(m&0xff00)|(t->rd&255); }
   t->vack=0; if(t->vreq){ if(++wait==12){ u16&m=vm[t->va]; if(t->vwr){ if(t->vbe&2)m=(m&255)|(t->vd&0xff00); if(t->vbe&1)m=(m&0xff00)|(t->vd&255);} t->vq=m; t->vack=1; } } else wait=0;
   t->eval(); t->clk=1;t->eval(); n++; };
 t->reset=1; t->vblank=0;t->io_we=0; for(int i=0;i<50;i++)tick(); t->reset=0; n=0;
 while(fr<frames){ long q=n%PF; t->vblank=q==0; t->io_we=q>=10&&q<26&&q%2==0; t->io_a=(q-10)/2; t->io_d=(q>=10&&q<26)?pad[(q-10)/2]:0; tick();
   if(n%PF==PF/2){ int f=++fr,k=f%400; pad[0]=pad[1]=0xff; if(f<700&&f>300){ if(k<6)pad[0]&=~1; if(k>=60&&k<66)pad[0]&=~0x10; } if(f>=330&&f<870&&f%10<5)pad[1]&=~2;
     if(f>930)W(0xc112)=0x140; if(f==1400){wb(0xc031,b(0xc031)|0x20);wb(0xc030,b(0xc030)|0x80);}
     if(f>=1700){ wb(0xc23f,wp); for(int i=0;i<4;i++){int a=0xc400+i*96; if(!(b(a)&2)){wb(a,1);W(a+4)=H[wp][i];wb(a+63,wp);}} W(0xc210)=W(0xcd10)+dx; W(0xc214)=W(0xcd14)+dy; if(f%40<20)pad[1]&=~D[dir]; if(f%8<4)pad[1]&=~2;
       for(int i=0;i<8;i++){int a=0xc400+i*96,on=b(a)&2,k=b(a+81); if(k>cnt[i])took++; cnt[i]=k; if(on&&!was[i])fired++; was[i]=on;} int k=b(0xcd3f); if(k){harm+=k;wb(0xcd3f,0);} } } }
 printf("weapon %d stand %d/%d dir %d FIRED %d TOOK %d HARM %d (round %02x, boss flags %02x, player %02x)\n",wp,dx,dy,dir,fired,took,harm,b(0xc100),b(0xcca0),b(0xc200)); }
