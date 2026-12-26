// Both processors at video memory at once. The arcade's runs sim/both.S; the console writes its place table, reads it back, and follows the changed colours and text.
#include "Vboard.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
static Vboard t; static int hist[40];
static void tick(){t.clk=0;t.eval();t.clk=1;t.eval();}
static void put(unsigned a,unsigned d){t.a=a;t.wd=d;t.wr=3;for(int i=0;i<13;i++)tick();t.wr=0;for(int i=0;i<5;i++)tick();}
static unsigned get(unsigned a){t.a=a;t.rd=1;unsigned p=0;for(int i=0;i<14;i++)tick();p=t.rdata;unsigned z=p;int late=0;for(int i=0;i<6;i++){tick();if(t.rdata!=z){z=t.rdata;late=i+1;}}if(late)hist[late]++;t.rd=0;for(int i=0;i<5;i++)tick();return p;}
int main(int c,char**v){ srand(atoi(v[1])); std::vector<unsigned short> tab(16384),pal(2048),txt(2048); long wrote=0,read=0,lost=0,late=0;
  t.reset=1;for(int i=0;i<2000;i++)tick();t.reset=0;for(int i=0;i<1100000;i++)tick();
  FILE*g=fopen("both.bin","rb");int h,l;put(0x3e0030,1);while((h=fgetc(g))>=0){l=fgetc(g);put(0x3e0032,h<<8|l);}put(0x3e0034,0x5243);if(!t.live){puts("not live");return 1;}
  for(int i=0;i<2048;i++){put(0x260000+i*2,0);put(0x2b0000+i*2,0);} for(int i=0;i<16384;i++)put(0x2c0000+i*2,tab[i]=0);
  for(int i=0;i<8;i++)get(0x3e0090+i*2); get(0x3e0080);get(0x3e0082);
  put(0x3e0038,1); int more=2;
  for(int turns=0;more;turns++){ if(turns>400){printf("not finished: rounds %u errors %u\n",get(0x2f0802),get(0x2f0800));break;} if(get(0x2f0804)==1) more--;       // the arcade has finished: once round again
    for(int i=0;i<60;i++){ for(int g=rand()%9;g;g--)tick(); int k=rand()&16383; if(rand()&1){put(0x2c0000+k*2,tab[k]=rand());wrote++;} else {read++;if(get(0x2c0000+k*2)!=tab[k])lost++;} }
    for(int w=0;w<8;w++){unsigned m=get(0x3e0090+w*2);for(int r=0;r<16;r++)if(m>>r&1)for(int i=0;i<16;i++){int e=w*256+r*16+i;pal[e]=get(0x260000+e*2);}}
    for(int w=0;w<2;w++){unsigned m=get(0x3e0080+w*2);for(int r=0;r<16;r++)if(m>>r&1)for(int i=0;i<64;i++){int e=w*1024+r*64+i;txt[e]=get(0x2b0000+e*2);}} }
  int tl=0,pl=0,xl=0; for(int i=0;i<16384;i++)if(get(0x2c0000+i*2)!=tab[i])tl++; for(int i=0;i<2048;i++){if(get(0x260000+i*2)!=pal[i])pl++;if(get(0x2b0000+i*2)!=txt[i])xl++;}
  printf("rounds %u, arcade read back wrong %u; console wrote %ld read %ld wrong %ld, wrong at the end %d; colours missed %d, letters missed %d; reads later than 280 ns:",get(0x2f0802),get(0x2f0800),wrote,read,lost,tl,pl,xl); for(int i=0;i<40;i++)if(hist[i])printf(" +%d:%d",i*20,hist[i]); puts(""); return 0; }
