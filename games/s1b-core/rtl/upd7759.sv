// SPDX-License-Identifier: GPL-3.0-or-later
// uPD7759 speech chip in slave mode: the processor hands it one byte for every request. Written for this project.
module upd7759(input clk,reset,input ce,        // ce: 640 kHz
    input rst_n,start_n,input wr,input [7:0] d,output reg drq,output busy,output reg signed [8:0] sample);
    localparam IDLE=0,START=1,FIRST=2,LAST=3,DUMMY1=4,MSB=5,LSB=6,DUMMY2=7,HEAD=8,COUNT=9,HIGH=10,LOW=11;
    reg [3:0] state; reg [16:0] left; reg [4:0] drop; reg [7:0] fifo,req,data; reg [6:0] rate; reg [8:0] nibbles; reg first,old; reg [3:0] step;
    assign busy=state!=IDLE;
    reg [7:0] size[0:127]; initial $readmemh("upd_step.hex",size);
    wire [3:0] n=state==HIGH?fifo[7:4]:data[3:0];
    wire signed [9:0] next=n[3]?$signed({sample[8],sample})-$signed({2'd0,size[{step,n[2:0]}]}):$signed({sample[8],sample})+$signed({2'd0,size[{step,n[2:0]}]});
    wire signed [5:0] move=$signed({2'd0,step})+(n[2:0]<2?-6'sd1:n[2:0]<4?6'sd0:n[2:0]==4?6'sd1:n[2:0]==7?6'sd3:6'sd2);
    always @(posedge clk) begin
        if(reset || !rst_n) begin state<=IDLE;drq<=0;sample<=0;step<=0;left<=0;drop<=0;fifo<=0;first<=0;old<=1;req<=0;data<=0;rate<=0;nibbles<=0; end
        else begin
            old<=start_n;
            if(wr) fifo<=d;
            if(state==IDLE) begin drq<=0; if(old && !start_n) begin state<=START;left<=0; end end
            else if(ce) begin
                if(drop!=0) begin drop<=drop-1'b1; if(drop==1) drq<=0; end
                if(left!=0) left<=left-1'b1;
                else begin
                    if(state!=START && state!=LOW) begin drq<=1;drop<=21; end
                    case(state)
                        START:begin req<=8'h10;left<=69;state<=FIRST; end
                        FIRST:begin left<=43;state<=LAST; end
                        LAST:begin left<=27;state<=req>fifo?IDLE:DUMMY1; if(req>fifo) drq<=0; end
                        DUMMY1:begin left<=31;state<=MSB; end
                        MSB:begin left<=43;state<=LSB; end
                        LSB:begin left<=35;state<=DUMMY2; end
                        DUMMY2:begin left<=35;state<=HEAD;first<=0; end
                        HEAD:begin
                            if(fifo!=0) first<=1;
                            case(fifo[7:6])
                                0:begin left<={{1'b0,fifo[5:0]}+1'b1,10'd0}-1'b1; if(fifo==0 && first) begin state<=IDLE;drq<=0; end sample<=0;step<=0; end
                                1:begin rate<=fifo[5:0]+1'b1;nibbles<=256;left<=35;state<=HIGH; end
                                2:begin rate<=fifo[5:0]+1'b1;left<=35;state<=COUNT; end
                                3:left<=35;
                            endcase end
                        COUNT:begin nibbles<=fifo+1'b1;left<=35;state<=HIGH; end
                        HIGH,LOW:begin
                            sample<=next[8:0]; step<=move<0?4'd0:move>15?4'd15:move[3:0];
                            if(state==HIGH) data<=fifo;
                            left<={rate,2'd0}-1'b1; nibbles<=nibbles-1'b1; state<=nibbles==1?HEAD:state==HIGH?LOW:HIGH; end
                        default:state<=IDLE;
                    endcase
                end
            end
        end
    end
endmodule
