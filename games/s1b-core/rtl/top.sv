// SPDX-License-Identifier: GPL-3.0-or-later
// System 16B games for the Mega EverDrive PRO: one core, the game file sets the memory map (see arcade68.sv).
// Derived board interface: krikzz/mega-ed-pub, SE example.

module top(
	
	inout  [15:0]MD_D,
	input  [23:1]MD_A,
	input  MD_ASn,
	input  MD_CASn,
	input  MD_CEHn,
	input  MD_CELn,
	input  MD_OEn,
	input  MD_WEHn,
	input  MD_WELn,
	input  MD_VCLK,
	input  MD_ECLK,
	input  MD_SRSTFn,
	output MD_CART,
	output MD_DTAKn,
	output MD_HRSTFn,
	output [3:0]MD_SMS,
	
	output MD_DDIR,
	output MD_DOEn,
	
	output MKEY_ACT,
	output MKEY_SET,
	
	output [21:0]PSR0_A,
	inout  [15:0]PSR0_D,
	output PSR0_OEn,
	output PSR0_WEn,
	output PSR0_LBn,
	output PSR0_UBn,
	output PSR0_CEn,
	
	output [21:0]PSR1_A,
	inout  [15:0]PSR1_D,
	output PSR1_OEn,
	output PSR1_WEn,
	output PSR1_LBn,
	output PSR1_UBn,
	output PSR1_CEn,
	
	output [17:0]SRM_A,
	inout  [15:0]SRM_D,
	output SRM_OEn,
	output SRM_WEn,
	output SRM_LBn,
	output SRM_UBn,
	output SRM_CEn,
	
	output [17:0]BRM_A,
	inout  [15:0]BRM_D,	
	output BRM_OEn,
	output BRM_WEn,
	output BRM_LBn,
	output BRM_UBn,
	
	inout  [9:0]FCI_IO,
	input  FCI_MOSI,
	input  FCI_SCK,
	output FCI_MISO,
	//input  DCLK,//shorted with FCI_SCK
	
	input  FPG_GPCK,
	inout  [4:0]FPG_GPIO,
	
	input  CLK,
	input  BTN,
	output LED_G,
	output LED_R,
	
	output DAC_MCLK, 
	output DAC_LRCK, 
	output DAC_SCLK, 
	output DAC_SDIN
	
);
    // Pin definitions and board-safe inactive levels follow Krikzz's SE mapper.
    assign FCI_IO=10'bzzzzzzzzzz;
    `ifdef EVERBOY_BROWSER
    assign FCI_IO[0]=1'b1;
    `else
    assign FCI_IO[2]=1'b1;
    assign FCI_MISO=1'bz;
    `endif
    assign FCI_IO[4]=1'b1;
    assign FCI_IO[6]=BTN;
    assign FPG_GPIO=5'bzzzzz;
    assign MD_SMS=4'bzzzz;
    assign MD_CART=1'b0;
    assign MD_DTAKn=1'bz;
    assign MKEY_ACT=1'b1;
    `ifdef EVERBOY_STARTUP_RESET
    assign MKEY_SET=1'b0;
    `else
    assign MKEY_SET=1'bz;
    `endif
    assign LED_G=1'bz;
    assign LED_R=1'bz;
    `ifdef EVERBOY_STARTUP_RESET
    // Hold the console in reset through mapper initialization.
    // At 50 MHz this 24-bit counter keeps reset asserted for about 336 ms.
    reg [23:0] hold_reset=0;
    reg [2:0] button=0, srst=0;
    always @(posedge CLK) srst<={srst[1:0],MD_SRSTFn};
    `ifdef EVERBOY_SE
    // SE clocks the hard reset counter on the falling edge. Drive only low.
    always @(negedge CLK) begin
    `else
    always @(posedge CLK) begin
    `endif
        button<={button[1:0],BTN};
        if (button[2:1]==2'b01) hold_reset<=0;
        else if (hold_reset!=1) hold_reset<=hold_reset-1'b1;
    end
    assign MD_HRSTFn=hold_reset!=1?1'b0:1'bz;
    wire console_reset=!srst[2] || hold_reset!=1;
    `else
    reg [23:0] button_reset_count=24'hffffff;
    reg old_button=0;
    always @(posedge CLK) begin
        old_button<=BTN;
        if(BTN && !old_button) button_reset_count<=24'd12500000;
        else if(button_reset_count!=0) button_reset_count<=button_reset_count-1'b1;
    end
    assign MD_HRSTFn=button_reset_count!=0?1'b0:1'bz;
    wire console_reset=!MD_SRSTFn || button_reset_count!=0;
    `endif
    assign FCI_MISO=1'bz;
    wire clk=CLK;
    // ---- the console's bus, sampled
    reg [2:0] rst=7; reg [23:1] a0,a1; reg [15:0] d0; reg cs0=0,cs1=0,oe0=0,oe1=0,oe2=0; reg [1:0] we0=0,we1=0,we2=0; reg live=0;
    always @(posedge clk) begin rst<={rst[1:0],console_reset}; a0<=MD_A;a1<=a0;d0<=MD_D; cs0<=!MD_CELn;cs1<=cs0; oe0<=!MD_CELn && !MD_OEn;oe1<=oe0;oe2<=oe1;
        we0<=(MD_CELn || MD_ASn)?2'd0:{!MD_WEHn,!MD_WELn};we1<=we0;we2<=we1; end
    wire wr_now=we1!=0 && we2==0;      // address, data and byte strobes have been steady for a clock
    wire [1:0] wbe=we1|we0; reg wr_go; reg [23:1] wa; reg [15:0] wd; reg [1:0] wb;
    always @(posedge clk) begin wr_go<=wr_now && !rst[2]; if(wr_now) begin wa<=a0;wd<=d0;wb<=wbe; end end
    // ---- fast RAM starts out cleared
    reg [18:0] clear_count=0; wire cleared=clear_count[18]; wire clearing=!cleared && !rst[2]; reg zero_we=0;
    reg [1:0] cc=0; always @(posedge clk) if(rst[2]) begin cc<=0;clear_count<=0; end else if(!cleared) begin cc<=cc+1'b1; if(cc==3) clear_count<=clear_count+1'b1; end
    always @(negedge clk) zero_we<=clearing && cc==1;
    // ---- registers
    wire regw=wr_go && wa[23:12]==12'h3e0; reg [11:0] art; reg [1:0] lut_we; reg [14:0] lut_d; reg [21:0] load_a; reg load_go; reg [15:0] load_d; reg [4:0] bank0,bank1;
    reg latch_wr; reg [7:0] latch_d; reg to_arc=0,arc_run=0;
    reg [2:0] load_n; reg loading;
    always @(posedge clk) begin
        lut_we<=0;latch_wr<=0;
        if(rst[2]) begin live<=0;art<=0;load_a<=0;loading<=0;load_n<=0;bank0<=0;bank1<=0; end
        else begin
            if(regw) case(wa[7:1])
                7'h08:art<=wd[11:0];                    // 3E0010
                7'h09:begin lut_we<=1;lut_d<=wd[14:0]; end          // 3E0012: a dot's console colour
                7'h0a:begin lut_we<=2;lut_d<=wd[14:0]; end          // 3E0014: and the one that takes turns with it
                7'h18:begin load_a<={wd[15:8],14'd0};to_arc<=wd[0]; end 7'h1c:arc_run<=wd[0];                        // 3E0030: where the next words go, {32 KB steps, 1 the fast RAM, 0 the second big memory}
                7'h19:if(!live) begin load_d<=wd;loading<=1;load_n<=0; end      // 3E0032: its next word
                7'h1a:if(cleared) live<=wd==16'h5243;   // 3E0034: the game takes over
                default:;
            endcase
            if(loading) begin load_n<=load_n+1'b1; if(load_n==7) begin loading<=0;load_a<=load_a+1'b1; end end
            if(asnd_we) begin latch_wr<=1;latch_d<=asnd; end else if(regw && wa[7:1]==7'h28) begin latch_wr<=1;latch_d<=wd[7:0]; end       // 3E0050: the menus have sounds too
            if(wr_go && live && wa[23:16]==8'h22 && wb[0]) begin if(wa[1]) bank1<=wd[4:0]; else bank0<=wd[4:0]; end
        end
    end
    // ---- arcade memory and the background keeper
    wire ram_at=live && a0[23:20]==4'h2 && a0[19:16]>=4; wire map_at=live && a0[23:13]==11'b0011_1100_000;
    reg [23:1] got_a; reg got,pend; wire steady=cs0 && cs1 && a0==a1;
    wire [15:0] cq,usedq,misses,pages0; wire rd_ack,scanning; wire [31:0] rows0,rows1,trows; wire [15:0] note; wire [3:0] edges; reg [18:0] ra; reg rmap;
    // a word counts as taken once the console has read it and moved on, whether or not its read strobe rises in between
    wire rd_end=oe2 && !oe1; reg [23:1] end_a; reg seen,took; wire leave=!oe0 || a0!=got_a; wire start=live && steady && we0==0 && we1==0 && !took && !pend && !got && (ram_at || map_at);
    always @(posedge clk) if(rst[2] || !live) begin got<=0;pend<=0;seen<=0;took<=0;end_a<=0; end else begin
        took<=0; if(oe0) end_a<=a0;
        if(pend) begin seen<=0; if(rd_ack) begin pend<=0;got<=cs0 && a0==got_a; end end
        else if(got) begin if(oe1 && a1==got_a) seen<=1; if((seen && leave) || !cs0 || a0!=got_a || we0!=0) begin got<=0;took<=seen; end end
        else if(start) begin pend<=1;got_a<=a0;ra<=a0[19:1];rmap<=map_at; end
    end
    wire arc_v,arc_w; wire [18:0] arc_a; wire [15:0] arc_d; wire [1:0] arc_b; wire [7:0] asnd,aouts; wire asnd_we; wire [15:0] sprq; wire served;
    // both processors write whenever they like, and the keeper takes one write at a time. The console's goes first, or waits here for the arcade's to end
    wire con_wr=wr_go && wa[23:20]==4'h2 && wa[19:16]>=4; wire wrbusy; reg cw_wait=0,aw_go=0,aw_wait=0,aw_ack=0; wire ar_ack; wire [15:0] arq;
    wire wr_free=!wrbusy && !aw_go; wire cw_go=live && (con_wr || cw_wait) && wr_free; wire arc_ack=aw_ack || ar_ack;
    always @(posedge clk) begin aw_go<=0;aw_ack<=0; if(!live) begin cw_wait<=0;aw_wait<=0; end else begin
        cw_wait<=(con_wr || cw_wait) && !wr_free;
        if(!arc_v) aw_wait<=0; else if(arc_w && !aw_ack) begin if(!aw_wait) begin if(wr_free && !con_wr && !cw_wait) begin aw_go<=1;aw_wait<=1; end end else if(wr_free) begin aw_wait<=0;aw_ack<=1; end end end end
    wire [2:0] tile0,tile1; wire speech; wire [17:0] bra; wire [15:0] brd; wire brdrive,brwe; wire [1:0] brbe;
    arcade68 arcade(.clk(clk),.reset(!live || !arc_run),.cold(!live),.cfg_we(regw && ((wa[7:4]==5 && wa[3:1]>=2) || wa[7:1]==7'h30)),.cfg_a(wa[3:1]-3'd2),.cfg_d(wd),.ra(bra),.rd(brd),.rdrive(brdrive),.rwe(brwe),.rbe(brbe),.rq(BRM_D),.vreq(arc_v),.vwr(arc_w),.va(arc_a),.vd(arc_d),.vbe(arc_b),.vack(arc_ack),.vq(arq),
        .spr_a(MD_A[11:1]),.spr_q(sprq),.io_we(regw && wa[7:4]==4'h4),.io_a(wa[3:1]),.io_d(wd[7:0]),.vblank(regw && wa[7:1]==7'h1d),.snd(asnd),.snd_we(asnd_we),.outs(aouts),.served(served),.tile0(tile0),.tile1(tile1),.speech(speech));
    wire bload=!live && loading && to_arc; assign BRM_A=live?bra:load_a[17:0]; assign BRM_D=bload?load_d:(live && brdrive)?brd:16'hzzzz;
    assign BRM_OEn=bload || (live && brdrive); assign BRM_WEn=live?!brwe:!(bload && load_n>=1 && load_n<=5); assign {BRM_UBn,BRM_LBn}=live?~brbe:2'b00;
    wire [17:0] ksa; wire [15:0] ksd; wire kdrive,kpulse; wire [1:0] kbe;
    keeper keep(.clk(clk),.reset(!live),.rd_req(start || pend),.rd_map(start?map_at:rmap),.c_a(start?a0[19:1]:ra),.rd_ack(rd_ack),.c_q(cq),
        .rd_done_map(took && rmap),.rd_done_dirty(rd_end && end_a[23:2]==22'h0f8020),.rd_dirty_hi(end_a[1]),
        .rd_done_pal(rd_end && end_a[23:4]==20'h3e009),.rd_pal(end_a[3:1]),.rd_begin(oe1 && !oe2),.note_a({a0[4],a0[3:1]}),.note(note),
        .ar_req(arc_v && !arc_w),.ar_a(arc_a),.ar_ack(ar_ack),.ar_q(arq),
        .wr_req(cw_go || aw_go),.wr_arc(aw_go),.w_a(aw_go?arc_a:wa[19:1]),.w_d(aw_go?arc_d:wd),.w_be(aw_go?arc_b:wb),.busy_wr(wrbusy),
        .reg_we(regw && wa[7:4]==2),.reg_a({1'b0,wa[3:1]}),.reg_d(wd),.used_a(a0[5:1]),.used_hi(a0[6]),.used_q(usedq),
        .scanning(scanning),.pages0(pages0),.misses(misses),.rows0(rows0),.rows1(rows1),.edges(edges),.text_rows(trows),
        .sa(ksa),.sd(ksd),.drive(kdrive),.pulse(kpulse),.be(kbe),.sq(SRM_D));
    reg kwe=0; always @(negedge clk) kwe<=kpulse && live;
    assign SRM_A=clearing?clear_count[17:0]:ksa; assign SRM_D=clearing?16'd0:kdrive?ksd:16'hzzzz;
    assign SRM_CEn=!(live || clearing); assign SRM_OEn=!live || kdrive; assign SRM_WEn=!(clearing?zero_we:kwe);
    assign SRM_LBn=!(clearing || kbe[0]); assign SRM_UBn=!(clearing || kbe[1]);
    // ---- game file in the big memory. The launcher's 32 KB come first in it; the windows look art up by code
    wire tile_at=MD_A[23:19]==5'b00110, text_at=MD_A[23:17]==7'b0011100, spr_at=MD_A[23:17]==7'b0011101;
    wire [4:0] page0=bank0,page1=bank1;     // the console's program says which 128 KB of the file each half of the tiles is
    wire [21:1] file=tile_at?{MD_A[17]?page1:page0,MD_A[16:1]}:text_at?{page0,3'd0,MD_A[13:1]}:spr_at?{art[10:6],MD_A[16:1]}:{1'b0,MD_A[20:1]};
    wire [21:1] place=live?file+21'h4000:MD_A[21:1];
    assign PSR0_A={1'b0,place}; assign PSR0_D=16'hzzzz; assign PSR0_OEn=MD_OEn; assign PSR0_WEn=1'b1; assign PSR0_LBn=0; assign PSR0_UBn=0;
    assign PSR0_CEn=MD_CELn || (live?!(MD_A[23:20]==0 || MD_A[23:19]==5'b00010 || tile_at || text_at || spr_at):1'b0);
    // ---- recolouring: four dots at once, each through its own copy of the tables. Two close colours in a chequerboard pass for one between them
    wire [6:0] base=text_at?{4'd0,MD_A[16:14]}:MD_A[17:11]; wire [15:0] lutq; reg [3:0] clear; genvar g;
    // the scaler: art bit 11 turns the sprite window into its buffer. 3E0070 restart / {over,idle,jobs done}, 3E0072 and 74 its mixing table, 3E0078-7E a job, 3E0800-BFF its answers
    wire scaled=art[11]; wire [15:0] shrunk,said; wire sidle,sover; wire [6:0] sdone; wire [20:0] sra; wire srq,srok; wire [15:0] srw; wire [21:0] p1a; wire p1ce;
    scaler #(0) shrink(.clk(clk),.reset(!live),.job_we(regw && wa[7:3]==5'h0f),.job_a(wa[2:1]),.job_d(wd),.restart(regw && wa[7:1]==7'h38),.tab_at(regw && wa[7:1]==7'h39),.tab_we(regw && wa[7:1]==7'h3a),.tab_d(wd),
        .rom_a(sra),.rom_req(srq),.rom_ok(srok),.rom_q(srw),.buf_a(MD_A[12:1]),.buf_q(shrunk),.ans_a(MD_A[9:1]),.ans_q(said),.idle(sidle),.over(sover),.done(sdone));
    generate for(g=0;g<4;g=g+1) begin: dot
        reg [3:0] t[0:2047],v[0:2047]; reg [3:0] q,r; reg odd; wire [3:0] p=(spr_at && scaled)?shrunk[g*4+:4]:PSR0_D[g*4+:4]; wire [10:0] at=spr_at?{1'b1,art[5:0],p}:{1'b0,base,p[2:0]}; assign lutq[g*4+:4]=clear[g]?4'd0:odd?r:q;
        always @(posedge clk) begin if(lut_we[0]) t[lut_d[14:4]]<=lut_d[3:0]; if(lut_we[1]) v[lut_d[14:4]]<=lut_d[3:0]; q<=t[at]; r<=v[at]; odd<=MD_A[2]^(g%2==0); clear[g]<=p==0 && !(tile_at && MD_A[18]); end
    end endgenerate
    // ---- answers
    reg [15:0] response;
    always @* casez(MD_A[8:1])
        8'h00:response=16'h5243; 8'h01:response=16'h1602; 8'h02:response={13'd0,wrbusy,live,cleared};
        8'h0b:response={5'd0,tile1,5'd0,tile0}; 8'h10:response={15'd0,scanning}; 8'h1e:response={served,7'd0,aouts}; 8'h16:response=misses;
        8'h30:response=rows0[31:16]; 8'h31:response=rows0[15:0]; 8'h32:response=rows1[31:16]; 8'h33:response=rows1[15:0]; 8'h34:response={12'd0,edges};
        8'h40,8'h41:response=note;
        8'b01001???:response=note;
        8'h38:response={sover,sidle,7'd0,sdone};
        8'b1???????:response=usedq;
        default:response=0;
    endcase
    assign MD_DDIR=!MD_CELn && !MD_OEn; assign MD_DOEn=1'b0;
    wire regs=MD_A[23:12]==12'h3e0; wire from_ram=MD_A[23:20]==4'h2 || MD_A[23:17]==7'b0011110;
    // Until the launcher hands over, 2F0000-2FFFFF still holds file data.
    // Only the control registers can override file reads before live.
    assign MD_D=MD_DDIR?(regs?(MD_A[11]?said:response):!live?PSR0_D:MD_A[23:16]==8'h2f ?sprq:from_ram?cq:(tile_at || text_at || spr_at)?lutq:PSR0_D):16'hzzzz;
    // ---- sound: the program and speech live in the second big memory
    wire [18:0] za; wire zce; wire [15:0] left,right; wire [7:0] missed;
    soundboard sound(.clk(clk),.straight(speech),.reset(!live),.latch_wr(latch_wr),.latch_d(latch_d),.rom_a(za),.rom_ce_n(zce),.rom_q(za[0]?PSR1_D[7:0]:PSR1_D[15:8]),.left(left),.right(right),.missed(missed));
    romport port(.clk(clk),.reset(!live),.snd_ce_n(zce),.snd_a(za[18:1]),.a(sra),.req(srq),.ok(srok),.q(srw),.pa(p1a),.pce_n(p1ce),.pd(PSR1_D));
    assign PSR1_A=live?p1a:load_a; assign PSR1_D=(!live && loading && !to_arc)?load_d:16'hzzzz; assign PSR1_LBn=0; assign PSR1_UBn=0;
    assign PSR1_CEn=live?p1ce:!(loading && !to_arc && load_n!=0 && load_n!=7); assign PSR1_WEn=live || !(loading && load_n>=1 && load_n<=5); assign PSR1_OEn=live?p1ce:1'b1;
    assign DAC_SCLK=1'b1;
    dac out(.clk(clk),.enabled(live),.left(left),.right(right),.mclk(DAC_MCLK),.lrck(DAC_LRCK),.sdin(DAC_SDIN));
endmodule
