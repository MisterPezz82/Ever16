// SPDX-License-Identifier: GPL-3.0-or-later
// YM2151 (OPM) sound chip, written for this project. All 32 operators share one datapath, 25 clocks each.
module opm(input clk,reset,input tick,          // tick: one clock in every 800, once per output sample (chip clock / 64)
    input wr,a0,input [7:0] d,output [7:0] status,output reg signed [15:0] left,right);
    // ---- registers. The per-channel and per-operator ones live in one memory, addressed by their own numbers
    reg [7:0] rf[0:255]; integer i; initial for(i=0;i<256;i=i+1) rf[i]=0;
    reg [7:0] ra,rq,sel; reg clearing=1; reg [7:0] cl=0;
    reg [7:0] noise,lfrq,tcon; reg [9:0] ta; reg [7:0] tb; reg [6:0] amd,pmd; reg [1:0] wave; reg lfo_hold; reg [31:0] key;
    reg [9:0] busy;
    wire w=wr && a0;
    wire [7:0] rwa=clearing?cl:sel; wire [7:0] rwd=clearing?8'd0:d;
    always @(posedge clk) begin if(clearing || (w && sel>=8'h20)) rf[rwa]<=rwd; rq<=rf[ra]; end
    reg fa,fb; reg [9:0] ca; reg [7:0] cb; reg [3:0] db; reg la,lb;
    assign status={busy!=0,5'd0,fb,fa};
    always @(posedge clk) begin
        if(reset) begin clearing<=1;cl<=0;sel<=0;noise<=0;lfrq<=0;tcon<=0;ta<=0;tb<=0;amd<=0;pmd<=0;wave<=0;lfo_hold<=0;key<=0;busy<=0;fa<=0;fb<=0;la<=0;lb<=0;db<=0;ca<=0;cb<=0; end
        else begin
            if(clearing) begin cl<=cl+1'b1; if(cl==255) clearing<=0; end
            if(busy!=0) busy<=busy-1'b1;
            if(tick) begin
                db<=db+1'b1;
                if(la) begin ca<=ca+1'b1; if(ca==1023) begin ca<=ta; if(tcon[2]) fa<=1; end end
                if(lb && db==15) begin cb<=cb+1'b1; if(cb==255) begin cb<=tb; if(tcon[3]) fb<=1; end end
            end
            if(wr && !a0) sel<=d;
            if(w) begin
                busy<=10'd800;
                case(sel)
                    8'h01:lfo_hold<=d[1];
                    8'h08:begin key[{2'd0,d[2:0]}]<=d[3];key[{2'd2,d[2:0]}]<=d[4];key[{2'd1,d[2:0]}]<=d[5];key[{2'd3,d[2:0]}]<=d[6]; end
                    8'h0f:noise<=d;
                    8'h10:ta[9:2]<=d;
                    8'h11:ta[1:0]<=d[1:0];
                    8'h12:tb<=d;
                    8'h14:begin tcon<=d; if(d[4]) fa<=0; if(d[5]) fb<=0; la<=d[0]; lb<=d[1]; if(d[0] && !la) ca<=ta; if(d[1] && !lb) cb<=tb; end
                    8'h18:lfrq<=d;
                    8'h19:if(d[7]) pmd<=d[6:0]; else amd<=d[6:0];
                    8'h1b:wave<=d[1:0];
                    default:;
                endcase
            end
        end
    end
    // ---- low frequency oscillator, noise, envelope clock: once per sample
    reg [29:0] lfo; reg [16:0] lfsr; reg [4:0] nc; reg nout; reg [1:0] ediv; reg [13:0] ecnt; reg estep;
    wire [7:0] ph=lfo[29:22]; reg [7:0] am0,pm0;
    always @* case(wave)
        0:begin am0=~ph; pm0=ph; end
        1:begin am0=ph[7]?8'd0:8'hff; pm0=am0^8'h80; end
        2:begin am0=ph[7]?{ph[6:0],1'b0}:~{ph[6:0],1'b1}; pm0=ph[6]?am0:~am0; end
        3:begin am0=lfsr[7:0]; pm0=am0^8'h80; end
    endcase
    reg [7:0] lam; reg signed [7:0] lpm; wire [14:0] amx=am0*amd; wire signed [15:0] pmx=$signed(pm0)*$signed({1'b0,pmd});
    wire [16:0] l1={lfsr[15:0],~(lfsr[16]^lfsr[13])}, l2={l1[15:0],~(l1[16]^l1[13])};
    wire [4:0] nf=~noise[4:0];
    wire hit1=nc>=nf; wire [4:0] n1=hit1?5'd0:nc+1'b1; wire hit2=n1>=nf;
    always @(posedge clk) if(reset) begin lfo<=0;lfsr<=0;nc<=0;nout<=0;ediv<=0;ecnt<=0;estep<=0;lam<=0;lpm<=0; end
        else if(tick) begin
            lfo<=lfo_hold?30'd0:lfo+({25'd0,1'b1,lfrq[3:0]}<<lfrq[7:4]);
            lfsr<=l2; nc<=hit2?5'd0:n1+1'b1; if(hit2) nout<=l2[16]; else if(hit1) nout<=l1[16];
            ediv<=ediv==2?2'd0:ediv+1'b1; estep<=ediv==2; if(ediv==2) ecnt<=ecnt+1'b1;
            lam<=amx[14:7]; lpm<=pmx[14:7];
        end
    // ---- tables
    reg [11:0] steps[0:767]; reg [11:0] sines[0:255]; reg [9:0] powers[0:255];
    initial begin $readmemh("opm_step.hex",steps); $readmemh("opm_sine.hex",sines); $readmemh("opm_power.hex",powers); end
    function [4:0] dtune(input [1:0] n,input [4:0] kc); reg [4:0] a,b,c; begin
        case(kc)
            0,1,2,3:begin a=0;b=1;c=2; end 4,5,6,7:begin a=1;b=2;c=(kc==4)?5'd2:5'd3; end
            8:begin a=1;b=2;c=4; end 9:begin a=1;b=3;c=4; end 10:begin a=1;b=3;c=4; end 11:begin a=1;b=3;c=5; end
            12:begin a=2;b=4;c=5; end 13:begin a=2;b=4;c=6; end 14:begin a=2;b=4;c=6; end 15:begin a=2;b=5;c=7; end
            16:begin a=2;b=5;c=8; end 17:begin a=3;b=6;c=8; end 18:begin a=3;b=6;c=9; end 19:begin a=3;b=7;c=10; end
            20:begin a=4;b=8;c=11; end 21:begin a=4;b=8;c=12; end 22:begin a=4;b=9;c=13; end 23:begin a=5;b=10;c=14; end
            24:begin a=5;b=11;c=16; end 25:begin a=6;b=12;c=17; end 26:begin a=6;b=13;c=19; end 27:begin a=7;b=14;c=20; end
            default:begin a=8;b=16;c=22; end
        endcase
        dtune=n==0?5'd0:n==1?a:n==2?b:c; end endfunction
    function [3:0] eginc(input [5:0] r,input [2:0] n); reg [7:0] p; begin
        // which of the eight steps get the larger increment
        case(r[1:0]) 0:p=8'b00000000; 1:p=8'b10001000; 2:p=8'b10101010; 3:p=8'b11101110; endcase
        if(r<2) eginc=0;
        else if(r<8) eginc=(r<6 || !(n[1:0]==0))?(r<6?{3'd0,n[0]}:4'd1):4'd0;
        else if(r<48) case(r[1:0]) 0:eginc={3'd0,n[0]}; 1:eginc={3'd0,n[0] || n==4}; 2:eginc={3'd0,n[1:0]!=0}; 3:eginc={3'd0,n!=0}; endcase
        else if(r<60) eginc=p[n]?(4'd2<<(r[3:2])):(4'd1<<(r[3:2]));
        else eginc=8; end endfunction
    // ---- one operator every 25 clocks: channel by channel, M1 C1 M2 C2
    reg run; reg [4:0] s,k; wire [2:0] ch=k[4:2]; wire [1:0] o=k[1:0]; wire [4:0] slot={o[0],o[1],ch};
    always @(posedge clk) if(reset || clearing) begin run<=0;s<=0;k<=0; end
        else if(tick) begin run<=1;s<=0;k<=0; end
        else if(run) begin if(s==23) begin s<=0; k<=k+1'b1; if(k==31) run<=0; end else s<=s+1'b1; end
    always @* case(s) 0:ra={5'h05,ch}; 1:ra={5'h06,ch}; 2:ra={5'h07,ch}; 3:ra={3'd6,slot}; 4:ra={3'd2,slot}; 5:ra={3'd3,slot};
        6:ra={3'd4,slot}; 7:ra={3'd5,slot}; 8:ra={3'd7,slot}; default:ra={5'h04,ch}; endcase
    reg [6:0] kc; reg [5:0] kf; reg [7:0] pa,r2,dm,tl,ka,d1,sr,cn;
    always @(posedge clk) case(s) 1:kc<=rq[6:0]; 2:kf<=rq[7:2]; 3:pa<=rq; 4:r2<=rq; 5:dm<=rq; 6:tl<=rq; 7:ka<=rq; 8:d1<=rq; 9:sr<=rq; 10:cn<=rq; default:; endcase
    // state: {key was down, envelope state, level, phase}
    reg [32:0] st[0:31]; reg [32:0] sq; reg st_we; reg [32:0] sd; reg [4:0] sa; initial for(i=0;i<32;i=i+1) st[i]={1'b0,2'd3,10'h3ff,20'd0};
    reg wipe; always @(posedge clk) begin sa<=clearing?cl[4:0]:slot; wipe<=clearing; if(st_we || wipe) st[sa]<=wipe?{1'b0,2'd3,10'h3ff,20'd0}:sd; sq<=st[sa]; end
    wire was=sq[32]; wire [1:0] es=sq[31:30]; wire [9:0] lev=sq[29:20]; wire [19:0] phase=sq[19:0];     // es: 0 attack 1 decay 2 sustain 3 release
    // pitch
    wire [3:0] note=kc[3:0]-{2'd0,kc[3:2]};
    reg signed [12:0] eff; reg [2:0] blk; reg [9:0] idx; reg low,high; reg [11:0] stq; reg [16:0] inc; reg signed [18:0] incd; reg [23:0] prod;
    wire signed [12:0] pmd1=pa[6:4]==0?13'sd0:pa[6:4]<6?($signed({{5{lpm[7]}},lpm})>>>(3'd6-pa[6:4])):($signed({{5{lpm[7]}},lpm})<<<(pa[6:4]-3'd5));
    wire [9:0] dt2=r2[7:6]==0?10'd0:r2[7:6]==1?10'd384:r2[7:6]==2?10'd500:10'd608;
    wire [4:0] dt=dtune(dm[5:4],kc[6:2]); wire [4:0] mul2=dm[3:0]==0?5'd1:{dm[3:0],1'b0};
    // envelope
    // Sample the gate once before the envelope decision at step 10.
    // Phase reset (12) and saved key history (16) must see that same
    // value. A later write is picked up on the next operator visit.
    reg kon;
    always @(posedge clk) if(reset) kon<=0; else if(run && s==9) kon<=key[slot];
    wire start=kon && !was; wire [1:0] es1=start?2'd0:(!kon && was)?2'd3:es;
    reg [1:0] es2; reg [9:0] lv1,lv2; reg [6:0] rsum; reg [5:0] rate; reg [3:0] einc;
    wire [4:0] ksr=kc[6:2]>>(~ka[7:6]);
    wire [6:0] rb=es2==0?{1'b0,ka[4:0],1'b0}:es2==1?{1'b0,d1[4:0],1'b0}:es2==2?{1'b0,r2[4:0],1'b0}:{1'b0,sr[3:0],2'b10};
    wire [9:0] sus={&sr[7:4],sr[7:4],5'd0};
    wire [28:0] ecs={15'd0,ecnt}<<rate[5:2]; wire eon=ecs[10:0]==0; wire [2:0] esel=rate[5:2]>11?ecs[rate[5:2]+:3]:ecs[13:11];
    wire signed [14:0] atk=$signed({5'b11111,~lv1})*$signed({1'b0,einc}); wire [10:0] add=lv1+einc;
    // sound
    reg signed [13:0] o1,o2,o3,out; reg signed [13:0] f0[0:7],f1[0:7]; initial for(i=0;i<8;i=i+1) begin f0[i]=0;f1[i]=0; end
    wire [2:0] con=cn[2:0]; wire [2:0] fbk=cn[5:3]; reg signed [14:0] ms; reg [9:0] mod; reg [19:0] ph2; reg [9:0] pt; reg neg,mute;
    wire signed [14:0] fsum=f0[ch]+f1[ch]; wire signed [14:0] fsh=fsum>>>(4'd10-fbk);
    reg [11:0] sinq; reg [13:0] att; reg [9:0] pwq; reg [12:0] vol;
    wire [9:0] amo=!d1[7] || pa[1:0]==0?10'd0:{2'd0,lam}<<(pa[1:0]-1'b1);
    wire [11:0] tot={2'd0,lv2}+{2'd0,tl[6:0],3'd0}+{2'd0,amo}; wire [9:0] env=tot>1023?10'h3ff:tot[9:0]; reg [9:0] envr;
    wire carrier=o==3 || con==7 || (o==1 && con>=4) || (o==2 && con>=5);
    reg signed [15:0] csum; reg signed [19:0] al,ar; wire signed [15:0] cnew=(o==0?16'sd0:csum)+(carrier?out:14'sd0);
    function signed [15:0] sat(input signed [19:0] v); sat=v>32767?16'sd32767:v<-32768?-16'sd32768:v[15:0]; endfunction
    always @(posedge clk) begin
        st_we<=0;
        if(reset) begin al<=0;ar<=0;left<=0;right<=0;o1<=0;o2<=0;o3<=0;csum<=0; end
        else if(run) case(s)
            5:eff<=$signed({3'd0,note,kf})+$signed({3'd0,dt2})+pmd1;
            6:begin low<=0;high<=0;blk<=kc[6:4];idx<=eff[9:0];
                if(eff<0) begin idx<=eff[9:0]+10'd768; blk<=kc[6:4]-1'b1; low<=kc[6:4]==0; end
                else if(eff>=1536) begin idx<=eff-13'sd1536; blk<=kc[6:4]+2'd2; high<=kc[6:4]>=6; end
                else if(eff>=768) begin idx<=eff-13'sd768; blk<=kc[6:4]+1'b1; high<=kc[6:4]==7; end end
            7:if(low) begin idx<=0;blk<=0; end else if(high) begin idx<=767;blk<=7; end
            8:stq<=steps[idx];
            9:inc<={stq,5'd0}>>(~blk);
            10:begin incd<=dm[6]?$signed({2'd0,inc})-$signed({14'd0,dt}):$signed({2'd0,inc})+$signed({14'd0,dt});
                lv1<=start && {ka[4:0],1'b0}+{1'b0,ksr}>=62 && ka[4:0]!=0?10'd0:lev; es2<=es1; end
            11:begin prod<=incd[17:0]*mul2;
                if(estep) begin if(es2==0 && lv1==0) es2<=sus==0?2'd2:2'd1; else if(es2==1 && lv1>=sus) es2<=2; end end
            12:begin ph2<=(start?20'd0:phase)+prod[20:1]; rsum<=rb+{2'd0,ksr}; end
            13:rate<=rb==0?6'd0:rsum>63?6'd63:rsum[5:0];
            14:einc<=eginc(rate,esel);
            15:begin lv2<=lv1; if(estep && eon) begin
                    if(es2==0) begin if(rate<62) lv2<=lv1+atk[13:4]; end
                    else lv2<=add>1023?10'h3ff:add[9:0]; end
                case(o) 0:mod<=fbk==0?10'd0:fsh[9:0];
                    1:mod<=(con==1 || con==2 || con==7)?10'd0:o1[10:1];
                    2:begin ms=con==0 || con==2?{o2[13],o2}:con==1?o1+o2:con==5?{o1[13],o1}:15'sd0; mod<=ms[10:1]; end
                    3:begin ms=con==2?o1+o3:con==3?o2+o3:con==5?{o1[13],o1}:con>=6?15'sd0:{o3[13],o3}; mod<=ms[10:1]; end endcase end
            16:begin st_we<=1;sd<={kon,es2,lv2,ph2}; pt<=ph2[19:10]+mod; envr<=env; end
            17:begin sinq<=sines[pt[8]?~pt[7:0]:pt[7:0]]; neg<=pt[9]; mute<=envr>10'h380; end
            18:att<={2'd0,sinq}+{2'd0,envr,2'd0};
            19:pwq<=powers[att[7:0]];
            20:vol<={1'b1,pwq,2'd0}>>att[13:8];
            21:out<=(ch==7 && o==3 && noise[7])?(nout?-$signed({3'd0,~envr,1'b0}):$signed({3'd0,~envr,1'b0})):mute?14'sd0:neg?-$signed({1'b0,vol}):$signed({1'b0,vol});
            22:begin case(o) 0:begin o1<=out;f0[ch]<=f1[ch];f1[ch]<=out; end 1:o2<=out; 2:o3<=out; default:; endcase csum<=cnew; end
            23:if(o==3) begin if(cn[6]) al<=al+csum; if(cn[7]) ar<=ar+csum; end
            default:;
        endcase
        else if(tick) begin left<=sat(al);right<=sat(ar);al<=0;ar<=0; end
    end
endmodule
