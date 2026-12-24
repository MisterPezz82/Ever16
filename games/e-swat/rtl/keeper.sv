// SPDX-License-Identifier: GPL-3.0-or-later
// The arcade's video memory in the cartridge's fast RAM, and the background keeper. The keeper walks the 41x29 cells in view of
// both layers, looks each cell's code up in the place table, and reports what has no place yet, which places are in use, and which
// rows and edge columns differ from what the console was last sent. The console always goes first; one access takes two clocks.
module keeper(input clk,reset,
    // console: rd_req is held until rd_ack with a steady address; wr_req is one clock
    input rd_req,input rd_map,input [18:0] c_a,output reg rd_ack,output reg [15:0] c_q,     // c_a: word address in 200000, or in the map window
    input rd_done_map,input rd_done_dirty,input rd_dirty_hi,input rd_done_pal,input [2:0] rd_pal,pal_a,output reg [15:0] pal_rows,                  // the console has finished taking a word
    input wr_req,input [18:0] w_a,input [15:0] w_d,input [1:0] w_be,output busy_wr,
    input reg_we,input [3:0] reg_a,input [15:0] reg_d,input [4:0] used_a,input used_hi,output reg [15:0] used_q,
    output scanning,output [15:0] pages0,output reg [15:0] misses,output [31:0] rows0,rows1,output reg [3:0] edges,output [31:0] text_rows,
    output reg [17:0] sa,output reg [15:0] sd,output reg drive,pulse,output reg [1:0] be,input [15:0] sq);
    function [2:0] page(input [3:0] p); case(p) 4:page=4;6:page=6;8:page=0;10:page=2;11:page=3;12:page=5;13:page=7;default:page=1; endcase endfunction
    reg textmode,front,wipe_first; reg [15:0] pg[0:1]; reg [4:0] y0[0:1]; reg y5[0:1]; reg [6:0] x0[0:1]; reg [31:0] rows[0:1],trows; reg rowen,alten; reg [4:0] rowr; reg [6:0] rowx; reg [15:0] pga;
    // Some rows of the front layer may stand elsewhere than the rest. Either one row, a running text; or the picture's last four, which then
    // come from other pages and follow the 25 rows above them in the console's map
    reg [31:0] oddrow; reg [4:0] oc,y0m; wire [4:0] od=oc-y0[0]; always @(posedge clk) begin oc<=reset?5'd0:oc+1'b1; y0m<=y0[0]+1'b1; oddrow[oc]<=rowen?oc==rowr:alten && od>=25; end
    reg [15:0] prows[0:7]; always @(posedge clk) pal_rows<=prows[pal_a];
    assign rows0=rows[0],rows1=rows[1],text_rows=trows,pages0=pg[0];
    // ---- where a cell of the console's 64x32 map comes from
    function [17:0] source(input l,input [4:0] r,input [5:0] c); reg r5,c6,alt; reg [3:0] p; reg [4:0] tr; reg [5:0] tc; reg [6:0] x; begin
        x=(!l && oddrow[r])?rowx:x0[l]; alt=alten && !l && oddrow[r]; tr=alt?r-y0m:r;
        r5=!alt && (y5[l]^(r<y0[l])); c6=x[6]^(c<x[5:0]); tc=c+6'd24;
        p=alt?pga[{1'b0,c6,2'b00}+:4]:pg[l][{r5,c6,2'b00}+:4];
        source=(textmode && !l)?{3'd3,4'd0,r,tc}:{3'd2,p,tr,c}; end endfunction
    function [14:0] code(input l,input [15:0] w); code=(textmode && !l)?{3'b100,w[11:0]}:{1'b0,l,w[12:0]}; endfunction
    // the finished word for the console: the table's place and palette, and whether the cell goes in front
    function [15:0] finish(input l,input [15:0] v,input w15); finish=v[15]?16'd0:{l?(front && w15):(textmode || front || w15),v[14:0]}; endfunction
    // ---- memory, one access of two clocks at a time. A new access can start on the clock the last one ends
    localparam MI=0,MR=1,M1=2,M2=3,MW=4,MO=5,MC=6,P1=7,P2=8;
    reg [3:0] ms; reg act,half,own; reg [15:0] q; reg ackm,acks; wire free=!act || half;
    reg m_go,m_wants,s_go,s_wants; reg [17:0] m_na,m_a,s_na,s_a; reg [15:0] m_nd,m_d,s_nd,s_d; reg [1:0] m_nb,m_b; reg m_nw,m_w,s_nw,s_w;
    wire m_now=free && (m_go || m_wants); wire s_now=free && !(m_go || m_wants) && ms!=M1 && ms!=MO && ms!=P1 && (s_go || s_wants);
    always @(posedge clk) begin
        ackm<=0;acks<=0;pulse<=0;
        if(reset) begin act<=0;half<=0;own<=0;drive<=0;sa<=0;sd<=0;be<=3;m_wants<=0;s_wants<=0; end
        else begin
            half<=act && !half;
            if(act && half) begin q<=sq;act<=0;drive<=0; if(own) ackm<=1; else acks<=1; end
            if(m_go) begin m_a<=m_na;m_d<=m_nd;m_b<=m_nb;m_w<=m_nw; end
            if(s_go) begin s_a<=s_na;s_d<=s_nd;s_w<=s_nw; end
            m_wants<=(m_go || m_wants) && !m_now; s_wants<=(s_go || s_wants) && !s_now;
            if(m_now) begin act<=1;own<=1;sa<=m_go?m_na:m_a;sd<=m_go?m_nd:m_d;drive<=m_go?m_nw:m_w;pulse<=m_go?m_nw:m_w;be<=(m_go?m_nw:m_w)?(m_go?m_nb:m_b):2'b11; end
            else if(s_now) begin act<=1;own<=0;sa<=s_go?s_na:s_a;sd<=s_go?s_nd:s_d;drive<=s_go?s_nw:s_w;pulse<=s_go?s_nw:s_w;be<=2'b11; end
        end
    end
    // ---- the console's side
    reg wp; reg [18:0] wa; reg [15:0] wd; reg [1:0] wb; reg cw15; reg [15:0] sentv; reg [17:0] senta; reg sent_ok;
    reg cl; reg [4:0] cr; reg [5:0] cc; reg due; reg [15:0] duev; reg [17:0] duea;       // due: the console has taken a map word, so remember what it was sent
    // A block copy takes each word about 160 ns after asking, sooner than a lookup can finish. So the next word is always looked up ahead:
    // the console names the first one (3E0022), and each one taken from here sends for the one after it.
    reg [11:0] pa; reg pv,pgo; reg [15:0] pq; wire hit=rd_map && pv && c_a[11:0]==pa; wire serve=rd_req && hit && !rd_ack;
    assign busy_wr=wp || ms==MW || ms==MO;
    wire palpage=wa[18:15]==6 && wa[14:11]==0; wire textpage=(wa[18:15]==11 && wa[14:11]==0) || palpage;     // what the console wants to hear about when it changes
    wire [15:0] merged={wb[1]?wd[15:8]:q[15:8],wb[0]?wd[7:0]:q[7:0]};
    wire [15:0] mapped=finish(cl,q==0?16'h8000:q,cw15);
    always @* begin
        m_go=0;m_na=duea;m_nd=wd;m_nb=wb;m_nw=0;
        case(ms)
            MI:if(wp) begin m_go=1;m_na={page(wa[18:15]),wa[14:0]};m_nw=!textpage; end
                else if(pgo) begin m_go=1;m_na=source(pa[11],pa[10:6],pa[5:0]); end
                else if(due) begin m_go=1;m_nd=duev;m_nb=3;m_nw=1; end
                else if(rd_req && !rd_ack && !hit) begin m_go=1;m_na=rd_map?source(c_a[11],c_a[10:6],c_a[5:0]):{page(c_a[18:15]),c_a[14:0]}; end
            M1:begin m_go=ackm;m_na={3'd5,code(cl,q)}; end
            P1:begin m_go=ackm;m_na={3'd5,code(pa[11],q)}; end
            MO:begin m_go=ackm && merged!=q;m_na={page(wa[18:15]),wa[14:0]};m_nw=1; end
            default:; endcase end
    always @(posedge clk) if(reset) begin ms<=MI;wp<=0;rd_ack<=0;pa<=0;pv<=0;pgo<=0;pq<=0;sent_ok<=0;due<=0;trows<=0;c_q<=0;prows[0]<=0;prows[1]<=0;prows[2]<=0;prows[3]<=0;prows[4]<=0;prows[5]<=0;prows[6]<=0;prows[7]<=0; end
        else begin
            rd_ack<=0;
            if(rd_done_pal) prows[rd_pal]<=0;
            if(rd_done_dirty) begin if(rd_dirty_hi) trows[31:16]<=0; else trows[15:0]<=0; end
            if(rd_done_map && sent_ok) begin due<=1;duev<=sentv;duea<=senta;sent_ok<=0; end
            case(ms)
                MI:if(wp) begin wp<=0;ms<=textpage?MO:MW; end
                    else if(pgo) begin pgo<=0;ms<=P1; end
                    else if(due) begin due<=0;ms<=MC; end
                    else if(rd_req && !rd_ack && !hit) begin cl<=c_a[11];cr<=c_a[10:6];cc<=c_a[5:0];ms<=rd_map?M1:MR; end
                MR:if(ackm) begin c_q<=q;rd_ack<=1;ms<=MI; end
                M1:if(ackm) begin cw15<=q[15];ms<=M2; end
                M2:if(ackm) begin c_q<=mapped;sentv<=mapped;senta<={6'b110111,cl,cr,cc};sent_ok<=1;rd_ack<=1;ms<=MI; end
                P1:if(ackm) begin cw15<=q[15];ms<=P2; end
                P2:if(ackm) begin pq<=finish(pa[11],q==0?16'h8000:q,cw15);pv<=1;ms<=MI; end
                MO:if(ackm) begin if(merged!=q) begin if(palpage) prows[wa[10:8]][wa[7:4]]<=1; else trows[wa[10:6]]<=1; ms<=MW; end else ms<=MI; end       // only a word that really changes marks its row
                MW,MC:if(ackm) ms<=MI;
                default:ms<=MI;
            endcase
            if(serve) begin c_q<=pq;rd_ack<=1;sentv<=pq;senta<={6'b110111,pa};sent_ok<=1;pa<=pa+1'b1;pv<=0;pgo<=1; end
            if(reg_we && reg_a==1) begin pa<=reg_d[11:0];pv<=0;pgo<=1; end
            else if(reg_we || wr_req) pv<=0;        // anything else that changes may change the answer
            if(wr_req) begin wp<=1;wa<=w_a;wd<=w_d;wb<=w_be; end
        end
    // ---- the walk. For each cell: its code, then what was last sent, then the code's place, back to back
    localparam S0=0,SU=1,SCLR=2,SRAW=3,SSENT=4,STAB=5,SEND=6,SPEND=7,SLIST=8,SGO=9,SLATE=10;
    reg [3:0] ss; reg [14:0] n; reg l; reg [4:0] i; reg [5:0] k; reg [14:0] key; reg w15; reg [15:0] old; reg [15:0] val; reg v1,v2,vch,vk0,vk40,vl; reg [4:0] vr;
    wire tm=textmode && !l; wire lastk=k==(tm?6'd39:6'd40), lasti=i==(tm?5'd27:5'd28), last=lastk && lasti && l; reg done;
    // the cell after this one
    wire [5:0] k1=lastk?6'd0:k+1'b1; wire [4:0] i1=!lastk?i:lasti?5'd0:i+1'b1; wire l1=l^(lastk && lasti);
    wire [4:0] r=y0[l]+i, rn=y0[l1]+i1; wire odd=!l && oddrow[r], oddn=!l1 && oddrow[rn]; wire [5:0] c=(odd?rowx[5:0]:x0[l][5:0])+k, cn=(oddn?rowx[5:0]:x0[l1][5:0])+k1;
    reg [15:0] umem[0:63]; reg [5:0] ua; reg [15:0] uq; reg uwe; reg [5:0] uwa; reg [15:0] uwd;
    always @(posedge clk) begin if(uwe) umem[uwa]<=uwd; uq<=umem[ua]; used_q<=umem[{used_hi,used_a}]; end
    assign scanning=ss!=S0 || v1 || v2;
    wire [15:0] tabv=finish(l,q,w15);
    always @* begin
        s_go=0;s_na={3'd2,15'd0};s_nd=0;s_nw=0;
        case(ss)
            SCLR:begin s_go=!s_wants && (acks || n==0);s_na={3'd5,n};s_nw=1; if(n==20480) s_go=0; end
            SGO:begin s_go=1;s_na=source(l,r,c); end
            SRAW:begin s_go=!s_wants;s_na={6'b110111,l,r,c}; end       // the code is on its way; ask for the sent copy
            SSENT:begin s_go=acks && !s_wants;s_na={3'd5,code(l,q)}; end            // the code has come
            SLATE:begin s_go=!s_wants;s_na={3'd5,key}; end              // it came while the console held up the sent copy: ask once that has begun
            SEND:if(acks) begin                                         // the place has come
                if(q==0) begin s_go=1;s_na={3'd5,key};s_nd=16'h8001;s_nw=1; end else if(!last) begin s_go=1;s_na=source(l1,rn,cn); end end
            SPEND:begin s_go=acks;s_na={3'd7,misses[14:0]};s_nd={1'b0,key};s_nw=1; end
            SLIST:begin s_go=acks && !last;s_na=source(l1,rn,cn); end
            default:; endcase end
    wire next=(ss==SEND && acks && q!=0) || (ss==SLIST && acks);
    always @(posedge clk) begin
        uwe<=0;v1<=0;v2<=v1;
        if(reset) begin ss<=S0;textmode<=0;front<=0;wipe_first<=0;rowen<=0;alten<=0;pga<=0;rowr<=0;rowx<=0;misses<=0;edges<=0;rows[0]<=0;rows[1]<=0;pg[0]<=0;pg[1]<=0;
            y0[0]<=0;y0[1]<=0;y5[0]<=0;y5[1]<=0;x0[0]<=0;x0[1]<=0;l<=0;i<=0;k<=0;n<=0; end
        else begin
            if(reg_we) case(reg_a)
                2:pg[0]<=reg_d; 3:pg[1]<=reg_d;
                4:begin y5[0]<=reg_d[13];y0[0]<=reg_d[12:8];x0[0]<=reg_d[6:0]; end
                5:begin y5[1]<=reg_d[13];y0[1]<=reg_d[12:8];x0[1]<=reg_d[6:0]; end
                6:pga<=reg_d;
                7:begin rowen<=reg_d[15];alten<=reg_d[14] && !reg_d[15];rowr<=reg_d[12:8];rowx<=reg_d[6:0]; end
                default:; endcase
            if(reg_we && reg_a==0) begin textmode<=reg_d[1];front<=reg_d[2];wipe_first<=reg_d[3]; if(reg_d[0]) begin ss<=SU;n<=0;misses<=0;edges<=0;rows[0]<=0;rows[1]<=0;l<=0;i<=0;k<=0; end end
            else case(ss)
                SU:begin uwe<=1;uwa<=n[5:0];uwd<=n==0; if(n==63) begin n<=0;ss<=wipe_first?SCLR:SGO; end else n<=n+1'b1; end
                SCLR:begin if(s_go) n<=n+1'b1; if(n==20480 && acks) ss<=SGO; end
                SGO:ss<=SRAW;
                SRAW:if(!s_wants) ss<=SSENT;
                SSENT:if(acks) begin w15<=q[15];key<=code(l,q);ss<=s_wants?SLATE:STAB; end
                SLATE:if(!s_wants) ss<=STAB;
                STAB:if(acks) begin old<=q;ss<=SEND; end
                SEND:if(acks) begin
                    v1<=1;vl<=l;vr<=r;vk0<=k==0 && !odd;vk40<=k==40 && !odd;val<=tabv;ua<=q[15]?6'd0:q[9:4];
                    vch<=q==0 || q==16'h8001 || tabv!=old; if(q==0) ss<=SPEND; else ss<=last?S0:SRAW; end
                SPEND:if(acks) begin misses<=misses+1'b1;ss<=SLIST; end
                SLIST:if(acks) ss<=last?S0:SRAW;
                default:;
            endcase
            if(next) begin k<=k1;i<=i1;l<=l1; end
            // the findings, two clocks behind
            if(v1) begin if(vch) begin if(vk0) edges[{vl,1'b0}]<=1; else if(vk40) edges[{vl,1'b1}]<=1; else rows[vl][vr]<=1; end end
            if(v2) begin uwe<=1;uwa<=ua;uwd<=uq|(16'd1<<val[3:0]); end
        end
    end
endmodule
