// SPDX-License-Identifier: GPL-3.0-or-later
// The arcade board's 68000 in the FPGA at 10 MHz, for any System 16B game. Program and work memory in the cartridge's second fast RAM.
// Where the board's memories stand differs from game to game (the arcade program sets its mapper chip itself), so the console's program says so
// before it lets the arcade run. The map after a reset is the commonest one. Settings, by cfg_a:
// 0 {work memory page, tile page (even; text is the page after it)}  1 {colours page, sprites page}  2 {pads and switches page, sound command page}
// 3 {page, 0} and 4 {address in it, bit 0: a write, else a read}: the access that says the end-of-picture work is done
// 5 {second, first}: which 512 bytes of work memory, 0-31, the console sees a copy of
// 6 {tile bank page, 0, 4 speech ROM in one run of 16 pages, 2 the sprite list moves as the program tells the mapper, 1 work memory at 3c000 in the fast RAM}
// The program is up to 512 KB: 000000 and 080000 are its two halves, each seen twice as on the board. Its fast RAM is full then, so work memory takes
// the 16 KB from 3c000 that Golden Axe, Bay Route and Dynamite Dux leave empty; with 256 KB of program it stays at 70000
module arcade68(input clk,reset,cold,
    output [17:0] ra,output [15:0] rd,output rdrive,output reg rwe,output [1:0] rbe,input [15:0] rq,      // fast RAM: 00000 program, 38000 or 1e000 work memory (words)
    // video memory through the keeper, which makes it wait its turn
    output reg vreq,output vwr,output [18:0] va,output [15:0] vd,output [1:0] vbe,input vack,input [15:0] vq,
    input [10:0] spr_a,output [15:0] spr_q,      // for the console: the sprite list, and from 400 a copy of what the program keeps at ffc000-ffc3ff
    input cfg_we,input [2:0] cfg_a,input [15:0] cfg_d,input io_we,input [2:0] io_a,input [7:0] io_d,input vblank,output reg [7:0] snd,output reg snd_we,output reg [7:0] outs,output reg served,output reg [2:0] tile0,tile1,output reg speech);
    reg [2:0] ph=0; reg p1=0,p2=0; always @(posedge clk) begin ph<=ph==4?3'd0:ph+1'b1; p1<=ph==0; p2<=ph==2; end      // 50 MHz / 5
    wire rw,as_n,lds_n,uds_n,fc0,fc1,fc2; wire [15:0] o; wire [23:1] a; reg [15:0] in; reg dtack=0,irq=0; wire iack=fc0 && fc1 && fc2 && !as_n;
    reg [3:0] rs=15; always @(posedge clk) rs<={rs[2:0],reset};
    fx68k cpu(.clk(clk),.extReset(rs[3]),.pwrUp(rs[3]),.enPhi1(p1),.enPhi2(p2),.eRWn(rw),.ASn(as_n),.LDSn(lds_n),.UDSn(uds_n),.E(),.VMAn(),.FC0(fc0),.FC1(fc1),.FC2(fc2),
        .BGn(),.oRESETn(),.oHALTEDn(),.DTACKn(!dtack),.VPAn(!iack),.BERRn(1'b1),.BRn(1'b1),.BGACKn(1'b1),.IPL0n(1'b1),.IPL1n(1'b1),.IPL2n(!irq),.iEdb(in),.oEdb(o),.eab(a));
    wire on=!as_n && !(uds_n && lds_n) && !iack; wire [1:0] be={!uds_n,!lds_n};
    reg [7:0] p_work,p_pal,p_spr,p_io,p_snd,p_end; reg [6:0] p_tile; reg [15:0] a_end; reg [4:0] see0,see1; reg low,moves; reg [7:0] p_bank;
    always @(posedge clk) if(cold) begin p_work<=8'hff;p_tile<=7'h20;p_pal<=8'h84;p_spr<=8'h44;p_io<=8'hc4;p_snd<=8'hfe;p_end<=8'hc4;a_end<=16'h0001;see0<=0;see1<=1;low<=0;moves<=0;speech<=0;p_bank<=8'h3f; end
        else if(cfg_we) case(cfg_a) 0:{p_work,p_tile}<=cfg_d[15:1]; 1:{p_pal,p_spr}<=cfg_d; 2:{p_io,p_snd}<=cfg_d; 3:p_end<=cfg_d[15:8]; 4:a_end<=cfg_d; 5:begin see1<=cfg_d[12:8];see0<=cfg_d[4:0]; end 6:begin p_bank<=cfg_d[15:8];low<=cfg_d[0];moves<=cfg_d[1];speech<=cfg_d[2]; end default:; endcase
        else if(moves && on && !rw && w==1 && a[23:16]==p_snd && a[5:1]==5'h19) p_spr<=o[7:0];      // Golden Axe puts its sprite list somewhere else for every picture
    wire pal=a[23:16]==p_pal; wire rom=a[23:20]==0, work=a[23:16]==p_work, vid=a[23:17]==p_tile || pal, spr=a[23:16]==p_spr, io=a[23:16]==p_io, sn=a[23:16]==p_snd && a[5:1]==3;
    wire ends=a[23:16]==p_end && a[15:1]==a_end[15:1] && rw==!a_end[0]; wire s0=a[13:9]==see0, s1=a[13:9]==see1;
    reg [7:0] sprh[0:1023],sprl[0:1023]; reg [15:0] sprq; reg [7:0] seeh[0:511],seel[0:511]; reg [15:0] q0,q1; reg qs; assign spr_q=qs?q1:q0; wire see=on && work && !rw && w==1 && (s0 || s1); reg [7:0] pad[0:7]; reg [2:0] w; reg busy; reg [15:0] sq;
    assign ra=work?{low?5'b01111:5'b11100,a[13:1]}:{a[19],a[17:1]}; assign rd=o; assign rdrive=on && work && !rw; assign rbe=rw?2'b11:be;
    assign va=pal?{4'h6,3'd0,a[12:1]}:a[16]?{4'hb,3'd0,a[12:1]}:{4'ha,a[15:1]}; assign vd=o; assign vbe=be; assign vwr=!rw;
    wire sprw=on && spr && !rw && w==1;       // some programs read their sprite list back
    always @(posedge clk) begin if(sprw && be[1]) sprh[a[10:1]]<=o[15:8]; if(sprw && be[0]) sprl[a[10:1]]<=o[7:0]; sprq<={sprh[a[10:1]],sprl[a[10:1]]}; end
    always @(posedge clk) begin
        q0<={sprh[spr_a[9:0]],sprl[spr_a[9:0]]}; q1<={seeh[spr_a[8:0]],seel[spr_a[8:0]]}; qs<=spr_a[10]; if(see && be[1]) seeh[{!s0,a[8:1]}]<=o[15:8]; if(see && be[0]) seel[{!s0,a[8:1]}]<=o[7:0]; if(io_we) pad[io_a]<=io_d;
        rwe<=on && work && !rw && w>=1 && w<=3; snd_we<=0; if(reset) begin outs<=0;tile0<=0;tile1<=1; end else if(on && !rw && w==1 && a[23:16]==p_bank && be[0]) begin if(a[1]) tile1<=o[2:0]; else tile0<=o[2:0]; end
        if(rs[3]) begin dtack<=0;w<=0;vreq<=0;busy<=0;irq<=0;served<=0; end else begin
            if(vblank) begin irq<=1;served<=0; end else if(iack) irq<=0;
            if(!on) begin dtack<=0;w<=0;vreq<=0;busy<=0; end
            else if(!dtack) begin
                w<=w==7?3'd7:w+1'b1;
                if(vid) begin if(!busy) begin vreq<=1;busy<=1; end else if(vack) begin vreq<=0;in<=vq;dtack<=1;if(ends) served<=1; end end
                else if(w==3) begin dtack<=1; in<=(rom||work)?rq:spr?sprq:io?{8'hff,pad[{a[13],a[2:1]}]}:16'hffff;
                    if(!rw) begin if(sn) begin snd<=o[7:0];snd_we<=1; end if(io && !a[13] && a[2:1]==0 && a[12]==0) outs<=o[7:0]; end if(ends) served<=1; end
            end
        end
    end
endmodule
