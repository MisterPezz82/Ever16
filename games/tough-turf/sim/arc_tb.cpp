// the arcade side alone: the FPGA's 68000 running the real program, with plain models of the memories. Dumps video memory for tools/arcview.py
#include "Varcade68.h"
#include "verilated.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef unsigned short u16; static u16 br[1<<18]; static u16 vm[1<<19]; static u16 spr[1024];
int main(int c,char**v){ setvbuf(stdout,0,_IOLBF,0); int frames=atoi(v[1]); const char*out=v[2]; std::vector<int> want; for(int i=3;i<c;i++)want.push_back(atoi(v[i]));
 FILE*f=fopen("build/prog.bin","rb"); for(int i=0;i<0x38000;i++){int h=fgetc(f),l=fgetc(f);if(l==EOF)break;br[i]=h<<8|l;} fclose(f);
 auto*t=new Varcade68; long n=0; const long PF=832640; int fr=0; long snds=0,vw=0; int wait=0; unsigned char pad[8]={0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff}; pad[4]=0x2c; pad[5]=0; int last=-1;
 auto tick=[&]{ t->clk=0;t->eval(); t->rq=br[t->ra];
   if(t->rwe){ u16&m=br[t->ra]; if(t->rbe&2)m=(m&255)|(t->rd&0xff00); if(t->rbe&1)m=(m&0xff00)|(t->rd&255); }
   t->vack=0; if(t->vreq){ if(++wait==12){ u16&m=vm[t->va]; if(t->vwr){vw++; if(t->vbe&2)m=(m&255)|(t->vd&0xff00); if(t->vbe&1)m=(m&0xff00)|(t->vd&255);} t->vq=m; t->vack=1; } } else wait=0;
   t->eval(); t->clk=1;t->eval(); n++; if(t->snd_we){snds++; if(snds<40)printf("frame %d sound %02x\n",fr,t->snd);} if(t->outs!=last){last=t->outs;printf("frame %d outs %02x\n",fr,last);} };
 t->reset=1;t->cold=1;t->cfg_we=0; t->vblank=0;t->io_we=0; for(int i=0;i<50;i++)tick(); t->cold=0;
 { const char*m=getenv("MAP"); if(!m)m="2040 5030 60ff 2000 0411 0804"; unsigned q[6]; sscanf(m,"%x %x %x %x %x %x",q,q+1,q+2,q+3,q+4,q+5); for(int i=0;i<6;i++){t->cfg_we=1;t->cfg_a=i;t->cfg_d=q[i];tick();} t->cfg_we=0; } long ends=0; int was=0;
 
 while(fr<frames){ t->reset=0; if(n%PF==0){ t->vblank=1; } else t->vblank=0;
   long q=n%PF; pad[0]=0xff; int k=fr%400; if(fr>300){ if(k<6)pad[0]&=~1; if(k>=30&&k<36)pad[0]&=~0x10; } pad[1]=(fr>300&&fr%10<5)?~0x02:0xff; pad[1]&=(fr/40%3==1)?~0x40:(fr/40%3==2)?~0x10:0xff;
   t->io_we=q>=10&&q<26&&q%2==0; t->io_a=(q-10)/2; t->io_d=(q>=10&&q<26)?pad[(q-10)/2]:0;
   tick(); if(t->served&&!was)ends++; was=t->served;
   if(n%PF==0){ fr++; for(int w:want)if(w==fr){ char p[200]; sprintf(p,"%s/f%05d.bin",out,fr); FILE*g=fopen(p,"wb"); fwrite(vm,2,1<<19,g); for(int a=0;a<1024;a++){ t->spr_a=a; tick(); n--; fwrite(&t->spr_q,2,1,g);} fwrite(br+0x38000,2,8192,g); fclose(g);} } }
 printf("pictures whose work ended %ld\n",ends); printf("frames %d sounds %ld video writes %ld work c022..: %04x round %04x\n",fr,snds,vw,br[0x38000+0x11],br[0x38000+0x80]); }
