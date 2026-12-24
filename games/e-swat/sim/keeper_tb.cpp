// The background keeper alone, with random console traffic during its walks: every walk must end, and every look-ahead word must match a slow lookup.
#include "Vkeeper.h"
#include "Vkeeper___024root.h"
#include <cstdio>
#include <cstdlib>
#include <vector>
#define K(x) t.rootp->keeper__DOT__##x
static Vkeeper t; static std::vector<unsigned short> mem(1<<18); static long now=0; static int oldpulse=0;
static void tick(){ t.sq=mem[t.sa]; t.clk=0;t.eval(); if(t.pulse){unsigned short&w=mem[t.sa]; if(t.be&2)w=(w&255)|(t.sd&0xff00); if(t.be&1)w=(w&0xff00)|(t.sd&255);} t.sq=mem[t.sa]; t.eval(); t.clk=1;t.eval();now++; }
static void reg(int a,int d){t.reg_we=1;t.reg_a=a;t.reg_d=d;tick();t.reg_we=0;}
static int rd(int a,int map){t.rd_req=1;t.rd_map=map;t.c_a=a;int n=0;do{tick();if(++n>3000)return -1;}while(!t.rd_ack);int v=t.c_q;t.rd_req=0;tick();if(map){t.rd_done_map=1;tick();t.rd_done_map=0;}return v;}
int main(int c,char**v){ srand(c>1?atoi(v[1]):1); int walks=c>2?atoi(v[2]):300; long longest=0,looked=0,wrong=0; int stuck=0,differ=0;
  for(auto&m:mem)m=rand(); t.reset=1;for(int i=0;i<20;i++)tick();t.reset=0;
  for(int w=0;w<walks;w++){ reg(2,rand());reg(3,rand());reg(4,rand()&0x3f7f);reg(5,rand()&0x3f7f); reg(6,rand()); reg(7,(rand()&3)<<14|(rand()&0x1f7f)); reg(0,1|(w%7==0?8:0)|(rand()&4)|(w%5==0?2:0)); long b=now;
    while(t.scanning){ int g=rand()%40; for(int i=0;i<g;i++)tick(); int o=rand()%10;
      if(o<4) { if(rd((4+rand()%8)<<15|(rand()&0x7fff),0)<0){puts("read never answered");return 1;} }
      else if(o<6){ t.wr_req=1;t.w_a=(o==4?11<<15|(rand()&0x7ff):8<<15|(rand()&0x7fff));t.w_d=rand();t.w_be=1+rand()%3;tick();t.wr_req=0;for(int i=0;i<16;i++)tick(); }
      else if(o==6) reg(1,rand()&0xfff);
      else if(o<9){ int a=rand()&0xfff; reg(1,a); bool wiping=K(ss)==1||K(ss)==2; int n=1+rand()%6,g2[6]; for(int i=0;i<n;i++){ for(int j=0;j<14;j++)tick(); if((g2[i]=rd((a+i)&0xfff,1))<0){puts("map read never answered");return 1;} }
        for(int i=0;i<n;i++){ reg(8,0); looked++; int z=rd((a+i)&0xfff,1); if(z!=g2[i] && !wiping) { wrong++; printf("word %d of run: ahead %04x slow %04x, walk %d state %d\n",i,g2[i],z,w,K(ss)); } } }
      if(now-b>2000000){ if(stuck++<3) printf("walk %d stuck: ss %d ms %d act %d s_wants %d m_wants %d acks %d v1 %d\n",w,K(ss),K(ms),K(act),K(s_wants),K(m_wants),K(acks),K(v1)); t.reset=1;for(int i=0;i<20;i++)tick();t.reset=0;break; } }
    if(now-b<2000000&&now-b>longest)longest=now-b; }
  // the same walk alone and with the console reading all through it must find the same things
  for(int i=0;i<200;i++)tick();
  for(auto&m:mem)m=rand()%5?rand():0;
  for(int w=0;w<walks;w++){ int a=rand(),b=rand(),x=rand()&0x3f7f,y=rand()&0x3f7f; auto keep=mem; std::vector<unsigned short> after; unsigned long long f[2][3];
    for(int p=0;p<2;p++){ mem=keep; reg(2,a);reg(3,b);reg(4,x);reg(5,y);reg(6,a^b);reg(7,(w&3)<<14|(b&0x1f7f));reg(0,1); long g0=now; while(t.scanning){ if(p){int g=rand()%30;while(g--)tick(); if(rd((4+rand()%8)<<15|(rand()&0x7fff),0)<0)return 1;} else tick(); if(now-g0>2000000){puts("stuck");return 1;} }
      f[p][0]=t.misses;f[p][1]=(unsigned long long)t.rows0<<32|t.rows1;f[p][2]=t.edges; if(!p)after=mem; }
    if(f[0][0]!=f[1][0]||f[0][1]!=f[1][1]||f[0][2]!=f[1][2]||after!=mem) { differ++; int m=0,at=-1; for(int i=0;i<(1<<18);i++) if(after[i]!=mem[i]){m++;at=i;} printf("walk %d: misses %llu/%llu rows %016llx/%016llx edges %llx/%llx, memory %d words differ, last %05x alone %04x with %04x before %04x\n",w,f[0][0],f[1][0],f[0][1],f[1][1],f[0][2],f[1][2],m,at,at<0?0:after[at],at<0?0:mem[at],at<0?0:keep[at]); } }
  { long bad=0,n=0; for(int w=0;w<60;w++){ int pg[2]={rand()&0xffff,rand()&0xffff},alt=rand()&0xffff,p[2]={rand()&0x3f7f,rand()&0x3f7f},o=(rand()&3)<<14|(rand()&0x1f7f);
      reg(2,pg[0]);reg(3,pg[1]);reg(4,p[0]);reg(5,p[1]);reg(6,alt);reg(7,o); for(int i=0;i<80;i++)tick();
      for(int i=0;i<200;i++){ int l=rand()&1,r=rand()&31,c=rand()&63,y0=p[l]>>8,x=p[l]&127,pp=pg[l],d=(r-(y0&31))&31,ty=(y0+d)&63; if(!l&&(o&0x8000)&&r==(o>>8&31)) x=o&127; else if(!l&&(o&0xc000)==0x4000&&d>=25){ x=o&127;pp=alt;ty=d-1; }
        int tx=(x+((c-(x&63))&63))&127; unsigned a=2<<15|((pp>>(((ty>>5)*2+(tx>>6))*4))&15)<<11|(ty&31)<<6|(tx&63); mem[a]=0x1234^i; mem[5<<15|(l?0x2000:0)|(mem[a]&0x1fff)]=0x0777; n++;
        int z=rd(l<<11|r<<6|c,1); if(t.sa!=0&&z!=(0x0777|((!l&&(mem[a]&0x8000))?0x8000:0))) bad++; mem[a]=rand(); } }
    printf("cells looked up %ld from the wrong place %ld; ",n,bad); wrong+=bad; }
  printf("map words %ld wrong %ld, walks that differ under console reads %d; ",looked,wrong,differ);
  printf("walks %d stuck %d longest %.0f us\n",walks,stuck,longest/50.0); return stuck||wrong||differ; }
