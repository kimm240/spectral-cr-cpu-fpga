// Alternative cr_q20_normpipe_parallel implementation; do not compile with baseline.
`timescale 1ns/1ps
/* Independent narrow-domain CR lanes. Each lane has its own start, input and
 * output handshake, done and status. On a nonzero lane status the consumer
 * must discard that lane's entire frame, including outputs already accepted.
 * This is not an AXI/DMA or frame scheduler; callers supply per-lane frames.
 */
module cr_q20_normpipe_parallel #(parameter integer LANES=4,parameter integer DIV_UNROLL=4)(
 input wire clk,input wire rst,input wire [8:0] bands,input wire [LANES-1:0] start,
 input wire [LANES-1:0] in_valid,output wire [LANES-1:0] in_ready,
 input wire [LANES*32-1:0] in_x,input wire [LANES*16-1:0] in_y,
 output wire [LANES-1:0] out_valid,input wire [LANES-1:0] out_ready,
 output wire [LANES*21-1:0] out_q20,output wire [LANES-1:0] out_last,
 output wire [LANES-1:0] done,output wire [LANES*2-1:0] status
);
`ifndef SYNTHESIS
 initial begin if(LANES<1||LANES>8)$fatal(1,"LANES must be in 1..8");end
`endif
 genvar i;
 generate for(i=0;i<LANES;i=i+1)begin: lane
  cr_integer_u32_q20_narrow_normpipe_hullnormfuse #(.DIV_UNROLL(DIV_UNROLL)) core(
   .clk(clk),.rst(rst),.start(start[i]),.bands(bands),
   .in_valid(in_valid[i]),.in_ready(in_ready[i]),.in_x(in_x[i*32+:32]),.in_y(in_y[i*16+:16]),
   .out_valid(out_valid[i]),.out_ready(out_ready[i]),.out_q20(out_q20[i*21+:21]),
   .out_last(out_last[i]),.done(done[i]),.status(status[i*2+:2]));
 end endgenerate
endmodule
