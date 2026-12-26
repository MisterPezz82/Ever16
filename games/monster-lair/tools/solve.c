/* SPDX-License-Identifier: GPL-3.0-or-later
   Four lines of 15 console colours for one arcade screen. An arcade colour may use one console colour, or two close ones in a
   chequerboard. The last LIVE colours of line 3 follow moving arcade colours and are not chosen here.
   solve FILE JOB TRIALS LAMBDA MU. File: MIX[512][512][4] (lab, penalty), offsets of the jobs, then a job: groups, live, {entries, line or -1}, {lab, weight, is tile} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define NA 12000
#define MG 256
static float MIX[512][512][4]; static int ng,NL,GN[MG],GF[MG],G0[MG]; static float E[NA][5],GW[MG];
static unsigned long long rs; static unsigned rnd(void){ rs^=rs<<13; rs^=rs>>7; rs^=rs<<17; return rs>>20; }
static float MU=1,X[4][NA],WW[NA],cur[NA]; static int nx;
static inline int top(int l){ return l==3?15-NL:15; }
static void minpair(int a,int b,float*o){ const float*m=MIX[a][b]; if(m[3]>1e8f) return; float m0=m[0],m1=m[1],m2=m[2],m3=m[3]; for(int i=0;i<nx;i++){ float p=X[0][i]-m0,q=X[1][i]-m1,r=X[2][i]-m2,c=p*p+q*q+r*r+m3*X[3][i]; o[i]=c<o[i]?c:o[i]; } }
static void fitline(int*ch,int nc,int rounds,int fresh){
    static float tmp[NA];
    for(int r=fresh?-1:0;r<rounds;r++){ int moved=0; for(int k=0;k<nc;k++){
        int n=r<0?k:nc; for(int i=0;i<nx;i++) cur[i]=1.f;
        for(int a=0;a<n;a++) if(a!=k) for(int b=a;b<n;b++) if(b!=k) minpair(ch[a],ch[b],cur);
        double best=1e30; int bc=0;
        for(int c=0;c<512;c++){ memcpy(tmp,cur,nx*4); minpair(c,c,tmp); for(int a=0;a<n;a++) if(a!=k) minpair(c,ch[a],tmp);
            float s=0; for(int i=0;i<nx;i++) s+=WW[i]*tmp[i]; if(s<best){best=s;bc=c;} }
        if(r<0||bc!=ch[k]) moved=1; ch[k]=bc; } if(!moved) break; } }
static double groupcost(int g,const int*ch,int nc,double lim){ double s=0; for(int e=G0[g];e<G0[g]+GN[g];e++){ float b=1.f,u=E[e][4]?MU:1.f; for(int i=0;i<nc;i++) for(int j=i;j<nc;j++){ const float*m=MIX[ch[i]][ch[j]]; float x=E[e][0]-m[0],y=E[e][1]-m[1],z=E[e][2]-m[2],c=x*x+y*y+z*z+m[3]*u; if(c<b) b=c; } s+=E[e][3]*b; if(s>lim) return 1e30; } return s; }
static void load(int*line,int l){ nx=0; for(int g=0;g<ng;g++) if(line[g]==l) for(int e=G0[g];e<G0[g]+GN[g];e++){ for(int q=0;q<3;q++) X[q][nx]=E[e][q]; X[3][nx]=E[e][4]?MU:1.f; WW[nx++]=E[e][3]; } }
int main(int ac,char**av){
    FILE*f=fopen(av[1],"rb"); int job=atoi(av[2]),trials=atoi(av[3]); float lam=atof(av[4]); MU=atof(av[5]); int off;
    if(fread(MIX,sizeof MIX,1,f)!=1) return 1;
    fseek(f,sizeof MIX+4*job,SEEK_SET); if(fread(&off,4,1,f)!=1) return 2; fseek(f,off,SEEK_SET); if(fread(&ng,4,1,f)!=1||fread(&NL,4,1,f)!=1) return 3; int n=0;
    for(int g=0;g<ng;g++){ int h[2]; if(fread(h,4,2,f)!=2) return 4; GN[g]=h[0];GF[g]=h[1];G0[g]=n;n+=h[0]; } if(n>NA||fread(E,20,n,f)!=(size_t)n) return 5; fclose(f);
    for(int a=0;a<512;a++) for(int b=0;b<512;b++) if(a!=b) MIX[a][b][3]=lam<0?1e9f:MIX[a][b][3]>1e8f?1e9f:MIX[a][b][3]*lam;
    rs=88172645463325252ULL+job*7919ULL; for(int i=0;i<20;i++) rnd();
    double best=1e30,sw=0; int bl[MG],bc[4][15],line[MG],ch[4][15]; memset(bc,0,sizeof bc); memset(ch,0,sizeof ch);
    for(int i=0;i<n;i++) sw+=E[i][3];
    for(int t=0;t<trials;t++){
        int fresh=t<trials/4||t<2;
        if(fresh) for(int i=0;i<ng;i++) line[i]=GF[i]>=0?GF[i]:(int)(rnd()&3);
        else { memcpy(line,bl,sizeof line); memcpy(ch,bc,sizeof ch); int m=1+rnd()%(1+ng/8); for(int i=0;i<m;i++){ int g=rnd()%ng; if(GF[g]<0) line[g]=rnd()&3; } }
        double tot=0,last=1e30;
        for(int it=0;it<14;it++){
            for(int l=0;l<4;l++){ load(line,l); if(nx) fitline(ch[l],top(l),it<2?1:2,fresh&&it==0); else if(fresh&&it==0) for(int k=0;k<15;k++) ch[l][k]=rnd()&511; }
            int moved=0; tot=0; for(int i=0;i<ng;i++){ double e=1e30; int b=0; for(int l=0;l<4;l++){ if(GF[i]>=0&&l!=GF[i]) continue; double c=groupcost(i,ch[l],top(l),e); if(c<e){e=c;b=l;} } if(line[i]!=b){line[i]=b;moved++;} tot+=e; }
            if(tot<best){ best=tot; memcpy(bl,line,sizeof bl); memcpy(bc,ch,sizeof bc); }
            if(!moved||tot>last*0.9995) break; last=tot; } }
    printf("%.8f",best/sw); for(int l=0;l<4;l++) for(int k=0;k<15;k++) printf(" %d",bc[l][k]); for(int g=0;g<ng;g++) printf(" %d",bl[g]); printf("\n"); return 0; }
