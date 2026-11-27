`timescale 1ns/1ps
// Experimental 4-wide input; maximum two tagged output samples per cycle.
// No DMA, AXI protocol, frame admission, CPU driver or physical integration.
module cr_q20_vector4_twodrain_experiment(
 input wire clk,rst,start,input wire [8:0] bands,
 input wire in_valid,output wire in_ready,input wire [31:0] in_x,
 input wire [15:0] y0,y1,y2,y3,
 output wire out_valid,input wire out_ready,output wire out_two,
 output wire [1:0] lane0,lane1,output wire [20:0] q0,q1,
 output wire last0,last1,output wire [3:0] done,output wire [7:0] status
);
 cr_q20_vector4_twodrain_core #(.LANES(4)) core(.clk(clk),.rst(rst),.bands(bands),.start({4{start}}),
 .in_valid(in_valid),.in_ready(in_ready),.in_x(in_x),.in_y({y3,y2,y1,y0}),.lane_in_ready(),
 .out_valid(out_valid),.out_ready(out_ready),.out_two(out_two),.out_lane0(lane0),.out_lane1(lane1),
 .out_q0(q0),.out_q1(q1),.out_last0(last0),.out_last1(last1),.done(done),.status(status));
endmodule
