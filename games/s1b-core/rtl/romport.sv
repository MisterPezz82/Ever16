// The second big memory, shared: the sound board has it whenever it likes (one 100 ns select for a new address, then it rests), the scaler in between.
// A word takes 5 clocks from a steady address. The memory must not stay selected for longer than 8 us, so it rests a clock now and then.
module romport(input clk,reset,input snd_ce_n,input [18:1] snd_a,input [20:0] a,input req,output reg ok,output reg [15:0] q,output [21:0] pa,output pce_n,input [15:0] pd);
    localparam [21:0] BASE=22'h100000;      // raw sprite memory: words from here
    reg [2:0] n; reg [5:0] many; wire mine=snd_ce_n && req && !ok && many!=63;
    assign pce_n=snd_ce_n && !mine; assign pa=snd_ce_n?BASE+{1'b0,a}:{4'd0,snd_a};
    always @(posedge clk) if(reset) begin n<=0;ok<=0;many<=0; end else begin
        if(!req) ok<=0; else if(n==4 && mine) begin ok<=1;q<=pd; end
        n<=mine?n+1'b1:3'd0; if(many==63) many<=0; else if(n==4 && mine) many<=many+1'b1; end
endmodule
