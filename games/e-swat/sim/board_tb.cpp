// Whole sound board: runs the game's own sound program, sending the commands MAME logged at the same times
#include "Vsoundboard.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
struct C{double t;int d;};
int main(int c,char**v){ std::vector<C> w; char l[99]; FILE*f=fopen(v[1],"r"); while(fgets(l,99,f)){ double t;unsigned d; if(sscanf(l,"%lf r c0 %x",&t,&d)==2) w.push_back({t,(int)d}); } fclose(f); double skip=atof(v[7])*1e6; if(skip>0){ std::vector<C> k; for(auto&x:w) if(x.t>=skip) k.push_back({x.t-skip,x.d}); w=k; }
 static unsigned char rom[0x80000]; f=fopen(v[2],"rb"); fseek(f,0x380000,SEEK_SET); size_t got=fread(rom,1,327680,f); fclose(f);
 double t1=atof(v[4]),from=atof(v[6]); FILE*o=fopen(v[3],"wb"),*g=fopen(v[5],"w"); auto m=new Vsoundboard; auto ck=[&]{ m->clk=0;m->eval();m->clk=1;m->eval(); };
 m->reset=1; for(int i=0;i<20;i++) ck(); m->reset=0; size_t i=0; long wait=0; int pd=0;
 for(long s=0;s*16.0<t1*1e6;s++){ for(int k=0;k<800;k++){ double now=s*16.0+k*0.02; m->latch_wr=0; if(i<w.size() && w[i].t-24<=now){ m->latch_wr=1;m->latch_d=w[i].d;i++; } m->rom_q=m->rom_ce_n?0xff:rom[m->rom_a&0x7ffff]; ck();
   if(m->t_wr){ int a=m->t_a; fprintf(g,"%.1f w %02x %02x\n",now+skip,a,m->t_d); } }
  if(s*16.0>=from*1e6){ short q[3]={(short)m->t_fm,(short)((short)(m->t_us<<7)>>7),(short)m->left}; fwrite(q,2,3,o); } }
 fclose(o); fclose(g); printf("%s: %zu of %zu commands, rom %zu, missed %d\n",v[1],i,w.size(),got,m->missed); }
