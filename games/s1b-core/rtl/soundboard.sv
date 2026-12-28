// SPDX-License-Identifier: GPL-3.0-or-later
// The System 16B sound board: Z80 at 5 MHz, YM2151 at 4 MHz, uPD7759 at 640 kHz, 2 KB of RAM. clk is 50 MHz.
module soundboard(input clk,reset,input straight,input latch_wr,input [7:0] latch_d,
    output reg [18:0] rom_a,output reg rom_ce_n,input [7:0] rom_q,       // rom_a: byte address in the sound ROM file
    output signed [15:0] left,right,output reg [7:0] missed);
    reg [3:0] div; reg cen; reg [9:0] sdiv; reg tick; reg [6:0] pdiv; reg pce; reg [2:0] pfrac;
    always @(posedge clk) if(reset) begin div<=0;cen<=0;sdiv<=0;tick<=0;pdiv<=0;pce<=0;pfrac<=0; end else begin
        div<=div==9?4'd0:div+1'b1; cen<=div==9; sdiv<=sdiv==799?10'd0:sdiv+1'b1; tick<=sdiv==799;
        pce<=0; if(pdiv==0) begin pce<=1; pfrac<=pfrac+1'b1; pdiv<=pfrac==7?7'd78:7'd77; end else pdiv<=pdiv-1'b1; end   // 78.125 clocks
    wire [15:0] a; wire [7:0] zo; reg [7:0] zi; wire m1n,mreq,iorq,rd,wrn; reg irq,nmi_n; reg [7:0] latch;
    T80s #(.Mode(0),.T2Write(1),.IOWait(1)) cpu(.RESET_n(!reset),.CLK(clk),.CEN(cen),.WAIT_n(1'b1),.INT_n(!irq),.NMI_n(nmi_n),.BUSRQ_n(1'b1),
        .M1_n(m1n),.MREQ_n(mreq),.IORQ_n(iorq),.RD_n(rd),.WR_n(wrn),.RFSH_n(),.HALT_n(),.BUSAK_n(),.A(a),.DI(zi),.DO(zo));
    reg [7:0] ram[0:2047]; reg [7:0] ramq; always @(posedge clk) begin if(!mreq && !wrn && a[15:11]==5'h1f) ram[a[10:0]]<=zo; ramq<=ram[a[10:0]]; end
    reg [5:0] ctl; wire iow=!iorq && !wrn && m1n, ior=!iorq && !rd && m1n; reg iow1,ior1,lrd1;
    wire iowr=iow && !iow1; reg urst,ustart; wire drq; wire [7:0] ost; wire signed [8:0] us; wire signed [15:0] ol,ora; wire ubusy;
    wire lrd=(ior && a[7:6]==3) || (!mreq && !rd && a[15:11]==5'h1d);
    opm fm(.clk(clk),.reset(reset),.tick(tick),.wr(iowr && a[7:6]==0),.a0(a[0]),.d(zo),.status(ost),.left(ol),.right(ora));
    upd7759 voice(.clk(clk),.reset(reset),.ce(pce),.rst_n(urst),.start_n(ustart),.wr(iowr && a[7:6]==2),.d(zo),.drq(drq),.busy(ubusy),.sample(us));
    reg drq1;
    always @(posedge clk) if(reset) begin iow1<=0;ior1<=0;lrd1<=0;irq<=0;nmi_n<=1;latch<=0;ctl<=0;urst<=0;ustart<=1;drq1<=0;missed<=0; end else begin
        iow1<=iow;ior1<=ior;lrd1<=lrd;drq1<=drq;nmi_n<=!drq;
        if(iowr && a[7:6]==1) begin ctl<=zo[5:0];ustart<=zo[7];urst<=zo[6]; end
        if(latch_wr) begin latch<=latch_d;irq<=1; if(irq) missed<=missed+1'b1; end else if(lrd1 && !lrd) irq<=0;
    end
    // sound ROM: the program at 0, speech in 16 KB pages from 10000. A new address gets one 100 ns select, then the memory rests
    // some boards select each speech chip with a line of its own; those of the scaling games count the pages through (straight)
    wire [1:0] cs=!ctl[5]?2'd3:!ctl[4]?2'd2:!ctl[3]?2'd1:2'd0; wire [18:0] want=a[15]?19'h10000+{1'b0,straight?ctl[3:0]:{cs,ctl[1:0]},a[13:0]}:{4'd0,a[14:0]}; wire romsel=!mreq && !rd && (!a[15] || a[15:14]==2);
    reg [2:0] n; reg have; reg [7:0] kept;
    always @(posedge clk) if(reset) begin rom_ce_n<=1;n<=0;have<=0;rom_a<=0;kept<=0; end
        else if(!rom_ce_n) begin n<=n+1'b1; if(n==4) begin rom_ce_n<=1;kept<=rom_q; end end
        else if(romsel && (!have || rom_a!=want)) begin rom_a<=want;have<=1;rom_ce_n<=0;n<=0; end
    always @* if(!iorq && !m1n) zi=8'hff; else if(!iorq) zi=a[7:6]==0?ost:a[7:6]==2?{!ubusy,7'd0}:a[7:6]==3?latch:8'hff;
        else if(!a[15] || a[15:14]==2) zi=kept; else zi=a[15:11]==(5'h1f) ? ramq:a[15:11]==(5'h1d) ? latch:8'hff;
    wire signed [17:0] fmono=ol+ora; wire signed [15:0] fmono_mid=fmono[17:2];
    // The board's output stage, once per sample: music loses its treble gently above 2 kHz, speech sharply, and speech is much the louder
    reg signed [23:0] m1,m2,l1,b1,l2,b2; reg signed [23:0] h1,h2; reg [2:0] ph; reg signed [15:0] o;
    wire signed [23:0] fin=$signed({fmono,1'b0})+fmono, vin=$signed({us,10'd0});     // both carry three extra bits
    wire signed [23:0] sum=(m2+l2)>>>3;
    always @(posedge clk) if(reset) begin m1<=0;m2<=0;l1<=0;b1<=0;l2<=0;b2<=0;h1<=0;h2<=0;ph<=0;o<=0; end else begin
        ph<=tick?3'd1:ph==0?3'd0:ph+1'b1;
        case(ph)
            1:begin m1<=m1+((fin-m1)>>>2); l1<=l1+(b1>>>2); l2<=l2+(b2>>>2)+(b2>>>5); end
            2:begin m2<=m2+((m1-m2)>>>1)+((m1-m2)>>>3); h1<=vin-l1-b1; h2<=l1-l2-(b2<<<1); end
            3:begin b1<=b1+(h1>>>2); b2<=b2+(h2>>>2)+(h2>>>5); end
            4:o<=sum>32767?16'sd32767:sum<-32768?-16'sd32768:sum[15:0];
            default:;
        endcase end
    assign left=o;assign right=o;
endmodule
