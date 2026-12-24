// SPDX-License-Identifier: GPL-3.0-or-later
// The arcade board's 68000 in the FPGA at 10 MHz. Program and work memory in the cartridge's second fast RAM, which nothing else uses.
module arcade68(input clk,reset,
    output [17:0] ra,output [15:0] rd,output rdrive,output reg rwe,output [1:0] rbe,input [15:0] rq,      // fast RAM: 00000 program, 38000 work memory
    // video memory through the keeper, which makes it wait its turn
    output reg vreq,output vwr,output [18:0] va,output [15:0] vd,output [1:0] vbe,input vack,input [15:0] vq,
    input [10:0] spr_a,output [15:0] spr_q,      // for the console: the sprite list, and from 400 a copy of what the program keeps at ffc000-ffc3ff
    input io_we,input [2:0] io_a,input [7:0] io_d,input vblank,output reg [7:0] snd,output reg snd_we,output reg [7:0] outs,output reg [5:0] bank,output reg served);
    reg [2:0] ph=0; reg p1=0,p2=0; always @(posedge clk) begin ph<=ph==4?3'd0:ph+1'b1; p1<=ph==0; p2<=ph==2; end      // 50 MHz / 5
    wire rw,as_n,lds_n,uds_n,fc0,fc1,fc2; wire [15:0] o; wire [23:1] a; reg [15:0] in; reg dtack=0,irq=0; wire iack=fc0 && fc1 && fc2 && !as_n;
    reg [3:0] rs=15; always @(posedge clk) rs<={rs[2:0],reset};
    fx68k cpu(.clk(clk),.extReset(rs[3]),.pwrUp(rs[3]),.enPhi1(p1),.enPhi2(p2),.eRWn(rw),.ASn(as_n),.LDSn(lds_n),.UDSn(uds_n),.E(),.VMAn(),.FC0(fc0),.FC1(fc1),.FC2(fc2),
        .BGn(),.oRESETn(),.oHALTEDn(),.DTACKn(!dtack),.VPAn(!iack),.BERRn(1'b1),.BRn(1'b1),.BGACKn(1'b1),.IPL0n(1'b1),.IPL1n(1'b1),.IPL2n(!irq),.iEdb(in),.oEdb(o),.eab(a));
    wire on=!as_n && !(uds_n && lds_n) && !iack; wire [1:0] be={!uds_n,!lds_n};
    wire rom=a[23:18]==0, work=a[23:16]==8'hff, vid=a[23:17]==7'b0100000 || a[23:16]==8'h84, spr=a[23:16]==8'h44, io=a[23:16]==8'hc4, sn=a[23:16]==8'hc0, bk=a[23:16]==8'hfe;
    reg [15:0] sram0[0:1023]; reg [7:0] seeh[0:511],seel[0:511]; reg [15:0] q0,q1; reg qs; assign spr_q=qs?q1:q0; wire see=on && work && !rw && w==1 && a[15:10]==6'b110000; reg [7:0] pad[0:7]; reg [2:0] w; reg busy; reg [15:0] sq;
    assign ra=work?{5'b11100,a[13:1]}:{1'b0,a[17:1]}; assign rd=o; assign rdrive=on && work && !rw; assign rbe=rw?2'b11:be;
    assign va=a[23:16]==8'h84 ?{4'h6,3'd0,a[12:1]}:a[16]?{4'hb,3'd0,a[12:1]}:{4'ha,a[15:1]}; assign vd=o; assign vbe=be; assign vwr=!rw;
    always @(posedge clk) begin
        q0<=sram0[spr_a[9:0]]; q1<={seeh[spr_a[8:0]],seel[spr_a[8:0]]}; qs<=spr_a[10]; if(see && be[1]) seeh[a[9:1]]<=o[15:8]; if(see && be[0]) seel[a[9:1]]<=o[7:0]; if(on && spr && !rw && w==1) sram0[a[10:1]]<=o; if(io_we) pad[io_a]<=io_d;
        rwe<=on && work && !rw && w>=1 && w<=3; snd_we<=0; if(reset) begin outs<=0;bank<=0; end
        if(rs[3]) begin dtack<=0;w<=0;vreq<=0;busy<=0;irq<=0;served<=0; end else begin
            if(vblank) begin irq<=1;served<=0; end else if(iack) irq<=0;
            if(!on) begin dtack<=0;w<=0;vreq<=0;busy<=0; end
            else if(!dtack) begin
                w<=w==7?3'd7:w+1'b1;
                if(vid) begin if(!busy) begin vreq<=1;busy<=1; end else if(vack) begin vreq<=0;in<=vq;dtack<=1; end end
                else if(w==3) begin dtack<=1; in<=(rom||work)?rq:io?{8'hff,pad[{a[13],a[2:1]}]}:16'hffff;
                    if(!rw) begin if(sn) begin snd<=o[7:0];snd_we<=1; end if(io) begin outs<=o[7:0];served<=1; end if(bk) bank<=o[5:0]; end end
            end
        end
    end
endmodule
