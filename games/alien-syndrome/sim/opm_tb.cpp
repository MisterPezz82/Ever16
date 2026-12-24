// Feed the logged writes to the YM2151 at the logged times and save what it plays
#include "Vopm.h"
#include "verilated.h"
#include <cstdio>
#include <vector>
struct W{double t;int p,d;};
int main(int c,char**v){ std::vector<W> w; char l[99]; FILE*f=fopen(v[1],"r"); while(fgets(l,99,f)){ double t;unsigned p,d; if(sscanf(l,"%lf w %x %x",&t,&p,&d)==3 && p<2) w.push_back({t,(int)p,(int)d}); }
 double t0=atof(v[3]),t1=atof(v[4]); FILE*o=fopen(v[2],"wb"); Vopm*m=new Vopm; auto ck=[&]{ m->clk=0;m->eval();m->clk=1;m->eval(); };
 m->reset=1; for(int i=0;i<9;i++) ck(); m->reset=0; for(int i=0;i<300;i++) ck();
 bool atomic=c>5; size_t i=0; long n=0; long start=0;
 for(long s=start;s*16.0<t1*1e6;s++){ for(int k=0;k<800;k++){ double now=s*16.0+k*0.02; m->tick=k==0; m->wr=0; if(i<w.size() && (atomic?(k>=700 && w[i].t<=s*16.0):w[i].t<=now)){ m->wr=1;m->a0=w[i].p;m->d=w[i].d;i++; } ck(); }
  short q[2]={(short)m->left,(short)m->right}; if(s*16.0>=t0*1e6) fwrite(q,2,2,o); }
 fclose(o); printf("%zu of %zu writes\n",i,w.size()); }
