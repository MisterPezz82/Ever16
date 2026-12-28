// SPDX-License-Identifier: GPL-3.0-or-later
// Shrinks System 16B sprites as the arcade board does, from the raw sprite memory, and cuts the result into console sprites.
// The console writes jobs of 4 words while it prepares a picture. Each is drawn a strip of 32 rows at a time into a strip memory, cut from
// the left into sprites of up to 4x4 tiles, and copied in the console's tile order into a buffer of 256 tiles for the block copy.
//   job 0 address of the picture   1 {bank[4:0],flip,pitch[7:0]}   2 {smooth,-,slot[3:0],v[4:0],h[4:0]}   3 rows (starts it)
//   answers: words 2j, 2j+1 {pieces[6:0],0,number of its first piece[7:0]}, {tiles,first tile in the buffer}; from word 128, pieces of 2 words {y,x}, {w-1,h-1,0000,tile}
// Smooth: a dot that would be dropped is mixed with the one kept beside it, and a row with the row kept beside it, through a table
// {slot,kept,dropped} the console fills in. An entry for a kept dot that isn't 0 must not be 0. A dropped 0 or 15 counts as 0.
module scaler #(parameter SMOOTH=1) (input clk,reset,
    input job_we,input [1:0] job_a,input [15:0] job_d,input restart,      // restart: forget all answers and the buffer. Only when idle
    input tab_at,tab_we,input [15:0] tab_d,         // tab_at: job_d..: slot<<6 | word; tab_we: 4 entries, first in the high bits
    output reg [20:0] rom_a,output reg rom_req,input rom_ok,input [15:0] rom_q,     // rom_ok: the word is here. rom_a stays until then
    input [11:0] buf_a,output reg [15:0] buf_q,input [8:0] ans_a,output reg [15:0] ans_q,
    output idle,output reg over,output reg [6:0] done);
    // ---- jobs
    reg [15:0] jobs[0:255]; reg [15:0] jq; reg [6:0] jin; reg [1:0] jw; reg [15:0] tiles4[0:4095]; reg [15:0] ans[0:511];
    always @(posedge clk) begin if(job_we) jobs[{jin[5:0],job_a}]<=job_d; jq<=jobs[{done[5:0],jw}]; end
    always @(posedge clk) if(reset || restart) jin<=0; else if(job_we && job_a==3) jin<=jin+1'b1;
    // ---- memories: the strip, and for each column which of its 4 bands of 8 rows hold something
    reg [3:0] strip[0:8191]; reg [3:0] sq,sd; reg [12:0] sr,sw; reg swe; reg [3:0] occ[0:255]; reg [3:0] oq,od; reg [7:0] orr,ow; reg owe;
    `ifdef VERILATOR
    integer i; initial begin for(i=0;i<8192;i=i+1) strip[i]=0; for(i=0;i<256;i=i+1) occ[i]=0; end     // the FPGA's own start out as 0
    `endif
    always @(posedge clk) begin if(swe) strip[sw]<=sd; sq<=strip[sr]; if(owe) occ[ow]<=od; oq<=occ[orr]; end
    reg [15:0] bd; reg [11:0] ba; reg bwe; always @(posedge clk) begin if(bwe) tiles4[ba]<=bd; buf_q<=tiles4[buf_a]; end
    reg [15:0] ad; reg [8:0] aa; reg awe; always @(posedge clk) begin if(awe) ans[aa]<=ad; ans_q<=ans[ans_a]; end
    // ---- the picture
    localparam IDLE=0,GET=1,ROW=2,ROW2=3,ROW3=4,WORD=5,DOTS=6,FLUSH=7,ENDROW=8,SCAN=9,CUT=10,REC=11,TILE=12,NEXT=13,HEAD0=14,HEAD1=15;
    reg [3:0] st; reg [2:0] n; reg [15:0] a,q,w; reg [7:0] pitch; reg flip; reg [4:0] bank,h,v,yf; reg smooth; reg [3:0] slot; reg [7:0] left,top; reg [4:0] y;
    reg second,again,part; reg [5:0] xf; reg [8:0] x; reg [7:0] xmax;
    wire [15:0] step={{8{pitch[7]}},pitch}; wire [5:0] ynext={1'b0,yf}+v;
    wire [3:0] raw=flip?w[3:0]:w[15:12]; wire [3:0] dot=raw==15?4'd0:raw; wire [6:0] xn={1'b0,xf}+h; wire keep=!xn[6];
    // ---- dots on their way: the last kept one waits for a dropped one behind it
    reg pv,e1,e2,e3,m1,m2,pass3; reg [3:0] pd,k1,d1,v2,v3; reg [7:0] px,x1,x2,x3; wire going=st==DOTS; wire flush=st==FLUSH && n==0;
    reg [3:0] thq,tvq; wire [3:0] v2m=SMOOTH && m2?thq:v2; wire [3:0] v3m=(SMOOTH && !pass3)?tvq:v3; reg [11:0] ta; reg [1:0] tn; reg [15:0] tw; reg tgo;
    generate if(SMOOTH) begin: mixing
        reg [3:0] mix[0:4095];
        wire [11:0] pa=tgo?ta:{slot,k1,d1}; always @(posedge clk) begin if(tgo) mix[pa]<=tw[15:12]; thq<=mix[pa]; end
        always @(posedge clk) tvq<=mix[{slot,sq,v2m}];
        always @(posedge clk) if(reset) begin tgo<=0;tn<=0;ta<=0; end else if(tab_at) ta<={tab_d[9:0],2'd0}; else if(tab_we) begin tw<=tab_d;tgo<=1;tn<=0; end
            else if(tgo) begin tw<=tw<<4;ta<=ta+1'b1;tn<=tn+1'b1;if(tn==3) tgo<=0; end
    end else begin always @* begin thq=0;tvq=0;tgo=0;ta=0;tn=0;tw=0; end end endgenerate
    // ---- cutting
    reg [8:0] c; reg [7:0] cp,cx; reg cv,in; reg [4:0] k; reg [3:0] bands; reg [1:0] pw; reg [1:0] tx,ty; reg [2:0] tr,td; reg rv; reg [1:0] rd; reg [2:0] rr; reg [7:0] rt; reg [7:0] tile,tile0; reg [12:0] rs; reg full;
    reg [7:0] piece,piece0; reg rec; reg [11:0] sh,ba1; reg last;
    wire [1:0] b0=bands[0]?2'd0:bands[1]?2'd1:bands[2]?2'd2:2'd3, b1=bands[3]?2'd3:bands[2]?2'd2:bands[1]?2'd1:2'd0;
    wire [3:0] many=(pw+3'd1)*((b1-b0)+3'd1)-1'b1;     // tiles of the piece, less one
    wire [1:0] ph=b1-b0;
    assign idle=st==IDLE && jin==done;
    always @* begin sr=st==TILE?{ty,tr,cx+{3'd0,tx,td}}:{y,x1}; orr=st==SCAN?c[7:0]:x2; end
    always @(posedge clk) if(reset) begin st<=IDLE;done<=0;over<=0;tile<=0;piece<=0;rom_req<=0;swe<=0;owe<=0;awe<=0;bwe<=0;pv<=0;e1<=0;e2<=0;e3<=0;cv<=0;rv<=0;full<=0; end else begin
        swe<=0;owe<=0;awe<=0;bwe<=0; if(restart) begin done<=0;tile<=0;piece<=0;over<=0;full<=0; end
        // the way of a dot: 1 table for a dropped neighbour, 2 table for the row before, 3 into the strip
        e1<=0; if(pv && (going || flush)) begin e1<=1;k1<=pd;d1<=dot;x1<=px;m1<=going && !keep && smooth; end
        if(going) begin pv<=keep; if(keep) begin pd<=dot;px<=x[7:0]; end end else if(flush) pv<=0;
        e2<=e1;x2<=x1;v2<=k1;m2<=m1; e3<=e2;x3<=x2;v3<=v2m;pass3<=!second;
        if(e3) begin swe<=1;sw<={y,x3};sd<=v3m; if(v3m!=0) begin owe<=1;ow<=x3;od<=oq|(4'd1<<y[4:3]);part<=1; if(x3>xmax) xmax<=x3; end end
        case(st)
        IDLE: begin n<=0;jw<=0; if(jin!=done && !restart) st<=GET; end
        GET: begin n<=n+1'b1; jw<=n[1:0]+1'b1; case(n) 1:a<=jq; 2:begin pitch<=jq[7:0];flip<=jq[8];bank<=jq[13:9]; end 3:begin h<=jq[4:0];v<=jq[9:5];slot<=jq[13:10];smooth<=jq[15] && SMOOTH!=0; end 4:begin left<=jq[7:0];st<=ROW; end default:; endcase
            yf<=0;y<=0;top<=0;xmax<=0;part<=0;piece0<=piece;tile0<=tile; end
        ROW: if(left==0) st<=part?SCAN:HEAD0; else begin a<=a+step;q<=a+step;yf<=ynext[4:0];again<=ynext[5];second<=0;st<=ROW2; end     // q: a row that is dropped
        ROW2: begin if(again) a<=a+step; st<=ROW3; end
        ROW3: begin x<=0;xf<={h[3:0],2'd0};rom_a<={bank,second?q:a};q<=q;rom_req<=1;st<=WORD; end
        WORD: if(rom_ok) begin w<=rom_q;last<=(flip?rom_q[15:12]:rom_q[3:0])==15;rom_a[15:0]<=rom_a[15:0]+(flip?16'hffff:16'd1);rom_req<=0;n<=0;st<=DOTS; end
        DOTS: begin w<=flip?w>>4:w<<4;xf<=xn[5:0];x<=x+keep;n<=n+1'b1;
            if(n==0) rom_req<=!last;        // the next word comes while this one's dots go
            if(n==3) begin n<=0; if(last || x>=9'd251) begin rom_req<=0;st<=FLUSH; end else st<=WORD; end end
        FLUSH: begin n<=n+1'b1; if(n==5) st<=ENDROW; end
        ENDROW: if(again && smooth && !second) begin second<=1;st<=ROW3; end
            else begin left<=left-1'b1; if(!part) top<=top+1'b1; else y<=y+1'b1; st<=(part && y==31)?SCAN:ROW; c<=0;cv<=0;in<=0; end
        SCAN: begin c<=c+1'b1;cv<=1;cp<=c[7:0];
            if(cv) begin owe<=1;ow<=cp;od<=0;
                if(in || oq!=0) begin
                    if(!in) begin in<=1;cx<=cp;k<=1;bands<=oq;pw<=0; end
                    else begin k<=k+1'b1;bands<=bands|oq; if(oq!=0) pw<=k[4:3]; if(k==31) begin st<=CUT;in<=0;cv<=0;c<={1'b0,cp}+1'b1; end end
                end else if(cp==xmax) begin st<=NEXT;cv<=0; end end end
        CUT: begin tx<=0;ty<=b0;tr<=0;td<=0;rv<=0;rt<=tile; if({1'b0,tile}+many>9'd254 || full || piece>=192) begin full<=1;over<=1; end
            awe<=!full;aa<=9'd128+{piece,1'b0};ad<={top+{b0,3'd0},cx};st<=REC; end
        REC: begin awe<=!full;aa<=9'd129+{piece,1'b0};ad<={pw,ph,4'd0,tile}; if(!full) piece<=piece+1'b1; st<=TILE; end
        TILE: begin {tr,td}<={tr,td}+1'b1; if({tr,td}==63) begin rt<=rt+1'b1; if(ty==b1) begin ty<=b0; tx<=tx+1'b1; end else ty<=ty+1'b1; end
            if({tr,td}==63 && ty==b1 && tx==pw) begin if(!full) tile<=rt+1'b1; st<=({1'b0,cx}+9'd32>{1'b0,xmax})?NEXT:SCAN;cv<=0; end end
        NEXT: begin y<=0;top<=top+8'd32;part<=0;xmax<=0;st<=left==0?HEAD0:ROW; end
        HEAD0: begin awe<=1;aa<={2'd0,done[5:0],1'b0};ad<={piece[6:0]-piece0[6:0],1'b0,piece0};st<=HEAD1; end
        HEAD1: begin awe<=1;aa<={2'd0,done[5:0],1'b1};ad<={tile-tile0,tile0};done<=done+1'b1;st<=IDLE; end
        endcase
        // dots read from the strip a clock ago go to the buffer, and leave the strip
        rv<=st==TILE;rd<=td[1:0];rr<=tr;rs<=sr;
        if(rv) begin swe<=1;sw<=rs;sd<=0;sh<={sh[7:0],sq}; if(rd==3) begin bwe<=!full;bd<={sh,sq}; end end
        ba1<={rt,tr,td[2]};ba<=ba1;
    end
endmodule
