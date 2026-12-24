#include "Vopm.h"
#include "Vopm___024root.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
struct W{double t;int p,d;};
int main(int c,char**v){ std::vector<W> w; char l[99]; FILE*f=fopen(v[1],"r"); while(fgets(l,99,f)){ double t;unsigned p,d; if(sscanf(l,"%lf w %x %x",&t,&p,&d)==3 && p<2) w.push_back({t,(int)p,(int)d}); }
 double t1=atof(v[2]); Vopm*m=new Vopm; auto ck=[&]{ m->clk=0;m->eval();m->clk=1;m->eval(); }; m->reset=1; for(int i=0;i<9;i++) ck(); m->reset=0; for(int i=0;i<300;i++) ck();
 size_t i=0; for(long s=0;s*16.0<t1*1e6;s++) for(int k=0;k<800;k++){ double now=s*16.0+k*0.02; m->tick=k==0; m->wr=0; if(i<w.size() && w[i].t<=now){ m->wr=1;m->a0=w[i].p;m->d=w[i].d;i++; } ck(); }
 auto r=m->rootp; printf("key %08x tcon %02x noise %02x lfrq %02x amd %d pmd %d wave %d\n",r->opm__DOT__key,r->opm__DOT__tcon,r->opm__DOT__noise,r->opm__DOT__lfrq,r->opm__DOT__amd,r->opm__DOT__pmd,r->opm__DOT__wave);
 for(int ch=0;ch<8;ch++){ auto R=[&](int a){return r->opm__DOT__rf[a];}; printf("ch%d rl/fb/con %02x kc %02x kf %02x pa %02x\n",ch,R(0x20+ch),R(0x28+ch),R(0x30+ch),R(0x38+ch)); int o[4]={0,16,8,24}; for(int x=0;x<4;x++){ int q=o[x]+ch; unsigned long long st=r->opm__DOT__st[q]; printf("  op%d dm %02x tl %02x ar %02x d1 %02x d2 %02x sr %02x | key %d es %d lev %d\n",x+1,R(0x40+q),R(0x60+q),R(0x80+q),R(0xa0+q),R(0xc0+q),R(0xe0+q),(int)(st>>32),(int)(st>>30&3),(int)(st>>20&1023)); } } }
