// The whole cartridge as the console sees it: top.sv with models of its three memory chips
module board(input clk,reset,input [23:0] a,input rd,input [1:0] wr,input [15:0] wd,output [15:0] rdata,output live,scanning,output [15:0] left);
    wire [15:0] md,pd,sd,qd; wire [21:0] pa,qa; wire poe,pce,qoe,qce,qwe; wire [17:0] sa; wire soe,swe,sce,slb,sub;
    assign md=wr!=0?wd:16'hzzzz; assign rdata=md;
    reg [7:0] rom[0:4194303]; initial $readmemh("rom.hex",rom);
    // the big memories answer 60 ns after select or a new address
    reg [2:0] sel; reg [21:0] pl; always @(posedge clk) begin pl<=pa; sel<=(pce || pa!=pl)?3'd0:sel==7?3'd7:sel+1'b1; end
    assign pd=(poe || pce)?16'hzzzz:(sel<3 || pa!=pl)?16'hdead:{rom[{pa[20:0],1'b0}],rom[{pa[20:0],1'b1}]};
    reg [15:0] snd[0:262143]; reg [2:0] qs; always @(posedge clk) begin qs<=qce?3'd0:qs==7?3'd7:qs+1'b1; if(!qce && !qwe) snd[qa[17:0]]<=qd; end
    assign qd=(qoe || qce)?16'hzzzz:qs<3?16'hdead:snd[qa[17:0]];
    reg [15:0] sram[0:262143]; reg [15:0] kd; reg [17:0] ka; reg kw; reg [1:0] kb; integer i; initial for(i=0;i<262144;i=i+1) sram[i]=16'hbeef;
    assign sd=(soe || sce)?16'hzzzz:sram[sa];
    always @(posedge clk) begin kw<=!swe && !sce;kd<=sd;ka<=sa;kb<={!sub,!slb}; if(kw && swe) sram[ka]<={kb[1]?kd[15:8]:sram[ka][15:8],kb[0]?kd[7:0]:sram[ka][7:0]}; end
    // the second fast RAM, taken as a slow one: it answers 60 ns after a new address, and a write must last 40 ns
    reg [15:0] brm[0:262143]; wire [17:0] ba; wire [15:0] bd; wire boe,bwe,blb,bub; reg [17:0] bl; reg [2:0] bs; reg [2:0] bw; reg [15:0] bdl; reg [1:0] bbl;
    reg [31:0] kt=0; initial for(i=0;i<262144;i=i+1) brm[i]=16'h5aa5;
    always @(posedge clk) begin bl<=ba; bs<=ba!=bl?3'd0:bs==7?3'd7:bs+1'b1; bw<=bwe?3'd0:bw==7?3'd7:bw+1'b1; bdl<=bd; bbl<={!bub,!blb};
`ifdef KILL    // the first player loses his energy and lives, 40 pictures after play begins, for 100 pictures: a quick way to CONTINUE?
        if(brm[18'h38487][0] && brm[18'h3801f][10] && brm[18'h38003][13] || kt>32'd33000000) kt<=&kt?kt:kt+1'b1; else kt<=0;
        if(kt>32'd33000000 && kt<32'd116000000 && bwe && bw==0) begin brm[18'h38044][15:8]<=0; brm[18'h3804c][7:0]<=0; end
`endif
        if(bwe && bw>=2) begin if(bbl[1]) brm[bl][15:8]<=bdl[15:8]; if(bbl[0]) brm[bl][7:0]<=bdl[7:0]; end end
    // for the test version: how often a player begins to die, and how often the arcade program asks whether one was touched
    integer died=0,asked=0; reg was1=0,was2=0,wasa=0; wire d1=brm[18'h38101]==0 && (brm[18'h38102]==16'h6562 || brm[18'h38102]==16'h6426),d2=brm[18'h38141]==0 && (brm[18'h38142]==16'h6562 || brm[18'h38142]==16'h6426),ask=ba==18'h18004 && !boe;
    always @(posedge clk) begin was1<=d1;was2<=d2;wasa<=ask; if((d1 && !was1) || (d2 && !was2)) begin died=died+1; $display("PLAYER DIED %0d, asked %0d times",died,asked); end if(ask && !wasa) begin asked=asked+1; if(asked%5000==0) $display("ASKED %0d, died %0d",asked,died); end end
    assign bd=boe?16'hzzzz:(ba!=bl || bs<2)?16'hdead:brm[ba];
    top dut(.BRM_A(ba),.BRM_D(bd),.BRM_OEn(boe),.BRM_WEn(bwe),.BRM_LBn(blb),.BRM_UBn(bub),.MD_D(md),.MD_A(a[23:1]),.MD_ASn(!(rd||wr!=0)),.MD_CASn(!rd),.MD_CEHn(1'b1),.MD_CELn(!(rd||wr!=0) || a[23:22]!=0),.MD_OEn(!rd),
        .MD_WEHn(!wr[1]),.MD_WELn(!wr[0]),.MD_VCLK(1'b0),.MD_ECLK(1'b0),.MD_SRSTFn(!reset),.PSR0_A(pa),.PSR0_D(pd),.PSR0_OEn(poe),.PSR0_CEn(pce),
        .PSR1_A(qa),.PSR1_D(qd),.PSR1_OEn(qoe),.PSR1_CEn(qce),.PSR1_WEn(qwe),
        .SRM_A(sa),.SRM_D(sd),.SRM_OEn(soe),.SRM_WEn(swe),.SRM_CEn(sce),.SRM_LBn(slb),.SRM_UBn(sub),.FCI_MOSI(1'b0),.FCI_SCK(1'b0),.FPG_GPCK(1'b0),.CLK(clk),.BTN(1'b0));
    assign live=dut.live;assign scanning=dut.scanning;assign left=dut.left;
endmodule
