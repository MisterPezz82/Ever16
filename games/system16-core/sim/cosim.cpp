// Serves the console emulator's cartridge accesses from the real FPGA code. Requests: {op, clock, address, data, byte mask}
#include "Vboard.h"
#include <cstdio>
#include <cstdlib>
static Vboard t; static long now=0,busy=0,worst=0,scans=0; static bool was=false; static long began=0,blocks=0;
static FILE*au=0; static long at=0;
static void tick(){ if(au&&++at==800){at=0;short q=t.left;fwrite(&q,2,1,au);} t.clk=0;t.eval();t.clk=1;t.eval();now++; if(t.scanning&&!was){began=now;scans++;} if(!t.scanning&&was){busy+=now-began;if(now-began>worst)worst=now-began;} was=t.scanning;}
static void put(unsigned a,unsigned d,int m){t.a=a;t.wd=d;t.wr=m;for(int i=0;i<13;i++)tick();t.wr=0;for(int i=0;i<5;i++)tick();}
int main(int c,char**v){
  FILE*q=fopen(v[1],"rb"),*r=fopen(v[2],"wb"); bool sound=c>3;
  t.reset=1;for(int i=0;i<2000;i++)tick();t.reset=0;for(int i=0;i<1100000;i++)tick();
  if(!getenv("LAUNCH")||!*getenv("LAUNCH")) { FILE*g=fopen("snd.bin","rb"); int h,l; put(0x3e0030,0,3); while((h=fgetc(g))>=0){l=fgetc(g);put(0x3e0032,h<<8|l,3);} fclose(g); g=fopen("prog.bin","rb"); put(0x3e0030,1,3); while((h=fgetc(g))>=0){l=fgetc(g);put(0x3e0032,h<<8|l,3);} fclose(g); put(0x3e0034,0x5243,3); }
  fprintf(stderr,"live %d\n",t.live); now=0; if(sound) au=fopen("sound.raw","wb"); long last[8]={0},hist[8][40]={{0}};
  #pragma pack(push,1)
  struct{unsigned char op;unsigned long long clk;unsigned a;unsigned short d,m;}m;
  #pragma pack(pop)
  long lag=0;
  while(fread(&m,sizeof m,1,q)==1){
    if(m.op=='Q')break;
    long to=(long)m.clk; while(now<to)tick();      // the arcade's own processor never rests
    if(now-to>lag)lag=now-to;
    if(m.op=='W'){if(t.rd){t.rd=0;for(int i=0;i<4;i++)tick();}put(m.a,m.d,m.m);continue;}
    // a block copy word: taken DMAT clocks after the address appears, the next address GAP clocks later. OEHOLD keeps the read strobe low between words
    static int dt=getenv("DMAT")?atoi(getenv("DMAT")):6,gap=getenv("GAP")?atoi(getenv("GAP")):6,hold=getenv("OEHOLD")!=0;
    if(m.op=='D'){ long keep=now; if(!hold){t.rd=0;for(int i=0;i<2;i++)tick();} t.a=m.a;t.rd=1;for(int i=0;i<dt;i++)tick(); unsigned short p=t.rdata; for(int i=0;i<gap-(hold?0:2);i++)tick(); if(!hold)t.rd=0; now=keep; blocks++; fwrite(&p,2,1,r);fflush(r);continue; }
    if(t.rd){t.rd=0;for(int i=0;i<4;i++)tick();}
    // a read: held for 330 ns, noting when the answer settles
    t.a=m.a;t.rd=1; int k=0; unsigned short p=0; for(int i=1;i<=17;i++){tick(); if(t.rdata!=p||i==1){p=t.rdata;k=i;}}
    t.rd=0; for(int i=0;i<5;i++)tick();
    int z=(m.a>>20)==2?0:(m.a>>17)==0x1d?1:(m.a>>17)==0x1e?2:(m.a>>17)==0x1f?3:4; hist[z][k]++;
    fwrite(&p,2,1,r);fflush(r);
  }
  const char*nm[5]={"arcade RAM","sprite art","map","registers","tiles and text"};
  for(int z=0;z<5;z++){printf("%s settled after (20 ns steps):",nm[z]);for(int i=0;i<40;i++)if(hist[z][i])printf(" %d:%ld",i,hist[z][i]);printf("\n");}
  printf("block copy words %ld\n",blocks); printf("scans %ld average %.0f us longest %.0f us, behind by at most %ld clocks\n",scans,scans?busy/50.0/scans:0,worst/50.0,lag); if(au)fclose(au);fflush(stdout);_Exit(0);
}
