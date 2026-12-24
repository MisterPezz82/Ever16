/* Four lines of 15 console colours for one set of arcade palettes. An arcade colour may use one console colour, or two
   close ones in a checkerboard. in: ML[512][3] scaled lab, MIX[512][512][4] (lab, penalty), then per job al[2128][3], w[2128], old line/cols unused */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#define NA 2128
static float MIX[512][512][4]; static int G0[192],GN[192];
typedef struct { float t[NA][3],w[NA]; } Job;
static unsigned long long rs; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs>>20; }
static inline float cst(const float*t,const float*m,float u){ float a=t[0]-m[0],b=t[1]-m[1],c=t[2]-m[2]; return a*a+b*b+c*c+m[3]*u; }
static float MU=1; /* how much more a mix costs in the background than in a character */
static float X[4][NA],WW[NA],cur[NA]; static int nx;
static void minpair(int a,int b,float*o){ const float*m=MIX[a][b]; if(m[3]>1e8f) return; float m0=m[0],m1=m[1],m2=m[2],m3=m[3]; for(int i=0;i<nx;i++){ float p=X[0][i]-m0,q=X[1][i]-m1,r=X[2][i]-m2,c=p*p+q*q+r*r+m3*X[3][i]; o[i]=c<o[i]?c:o[i]; } }
static double fitline(int*ch,int fixed,int rounds,int fresh){
    double tot=0; static float tmp[NA];
    int k0=fixed>=0; if(fixed>=0) ch[0]=fixed; int have=fresh?k0:15;
    for(int r=fresh?-1:0;r<rounds;r++){ int moved=0; for(int k=k0;k<15;k++){
        int n=r<0?k:15; for(int i=0;i<nx;i++) cur[i]=1.f;
        for(int a=0;a<n;a++) if(a!=k) for(int b=a;b<n;b++) if(b!=k) minpair(ch[a],ch[b],cur);
        double best=1e30; int bc=0;
        for(int c=0;c<512;c++){ memcpy(tmp,cur,nx*4); minpair(c,c,tmp); for(int a=0;a<n;a++) if(a!=k) minpair(c,ch[a],tmp);
            float s=0; for(int i=0;i<nx;i++) s+=WW[i]*tmp[i]; if(s<best){best=s;bc=c;} }
        if(r<0||bc!=ch[k]) moved=1; ch[k]=bc; tot=best; } if(!moved) break; }
    (void)have; return tot; }
static double groupcost(Job*J,int g,const int*ch){ double s=0; for(int e=G0[g];e<G0[g]+GN[g];e++) if(J->w[e]>0){ float b=1.f; for(int i=0;i<15;i++) for(int j=i;j<15;j++){ float c=cst(J->t[e],MIX[ch[i]][ch[j]],e<1024?MU:1.f); if(c<b) b=c; } s+=J->w[e]*b; } return s; }
static void load(Job*J,int*act,int na,int*line,int l){ nx=0; for(int i=0;i<na;i++) if(line[i]==l) for(int e=G0[act[i]];e<G0[act[i]]+GN[act[i]];e++) if(J->w[e]>0){ for(int q=0;q<3;q++) X[q][nx]=J->t[e][q]; X[3][nx]=e<1024?MU:1.f; WW[nx++]=J->w[e]; } }
int main(int ac,char**av){
    FILE*f=fopen(av[1],"rb"); int job=atoi(av[2]),trials=atoi(av[3]); int black=atoi(av[4]); float lam=atof(av[5]); if(ac>6) MU=atof(av[6]);
    if(fread(MIX,sizeof MIX,1,f)!=1) return 1; Job*J=malloc(sizeof*J); fseek(f,(long)sizeof(Job)*job,SEEK_CUR); if(fread(J,sizeof*J,1,f)!=1) return 2; fclose(f);
    for(int a=0;a<512;a++) for(int b=0;b<512;b++) if(a!=b) MIX[a][b][3]=lam<0?1e9f:MIX[a][b][3]>1e8f?1e9f:MIX[a][b][3]*lam;
    for(int g=0;g<128;g++){ G0[g]=g*8; GN[g]=8; } GN[0]=64; for(int g=0;g<64;g++){ G0[128+g]=1024+g*16+1; GN[128+g]=14; }
    int act[192],na=0; for(int g=0;g<192;g++){ if(g>=1&&g<8) continue; double s=0; for(int e=G0[g];e<G0[g]+GN[g];e++) s+=J->w[e]; if(s>0) act[na++]=g; }
    rs=88172645463325252ULL+job*7919ULL; for(int i=0;i<20;i++) rnd();
    double best=1e30; int bl[192],bc[4][15],line[192],ch[4][15];
    for(int t=0;t<trials;t++){
        int fresh=t<trials/3||t<2;
        if(fresh) for(int i=0;i<na;i++) line[i]=rnd()&3;
        else { memcpy(line,bl,sizeof line); memcpy(ch,bc,sizeof ch); int n=1+rnd()%(1+na/8); for(int i=0;i<n;i++) line[rnd()%na]=rnd()&3; }
        double tot=0,last=1e30;
        for(int it=0;it<14;it++){
            for(int l=0;l<4;l++){ load(J,act,na,line,l); if(nx) fitline(ch[l],l==0?black:-1,it<2?1:2,fresh&&it==0); else if(fresh&&it==0) for(int k=0;k<15;k++) ch[l][k]=rnd()&511; if(l==0) ch[0][0]=black; }
            int moved=0; tot=0; for(int i=0;i<na;i++){ double e=1e30; int b=0; for(int l=0;l<4;l++){ double c=groupcost(J,act[i],ch[l]); if(c<e){e=c;b=l;} } if(line[i]!=b){line[i]=b;moved++;} tot+=e; }
            if(tot<best){ best=tot; memcpy(bl,line,sizeof bl); memcpy(bc,ch,sizeof bc); }
            if(!moved||tot>last*0.9995) break; last=tot; } }
    double sw=0; for(int e=0;e<2048;e++) sw+=J->w[e];
    printf("%.8f",best/sw); for(int l=0;l<4;l++) for(int k=0;k<15;k++) printf(" %d",bc[l][k]); printf("\n");
    return 0; }
