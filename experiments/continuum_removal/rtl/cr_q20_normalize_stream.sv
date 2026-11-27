`timescale 1ns/1ps
// Experimental ordered CR normalization service, not a complete CR core.
// Den==0 returns error and zero. Num>=den saturates to 1.0 in Q1.20.
// Tags follow transactions; frame-level invalidation remains the caller's job.
module cr_q20_normalize_stream #(parameter integer TAG_W=12)(
 input wire clk,input wire rst,input wire in_valid,output wire in_ready,
 input wire [41:0] in_num,input wire [41:0] in_den,input wire [TAG_W-1:0] in_tag,
 output wire out_valid,input wire out_ready,output wire [20:0] out_q,
 output wire [TAG_W-1:0] out_tag,output wire out_error
);
 wire bad=(in_den==0),unity=!bad&&(in_num>=in_den);
 wire [41:0] safe_n=(bad||unity)?42'd0:in_num,safe_d=(bad||unity)?42'd1:in_den;
 wire [TAG_W+1:0] meta;wire [19:0] fractional;wire divider_error;
 cr_q20_divider_pipeline #(.TAG_W(TAG_W+2)) div(.clk(clk),.rst(rst),.in_valid(in_valid),.in_ready(in_ready),
  .in_num(safe_n),.in_den(safe_d),.in_tag({bad,unity,in_tag}),.out_valid(out_valid),.out_ready(out_ready),
  .out_q(fractional),.out_tag(meta),.out_error(divider_error));
 assign out_tag=meta[TAG_W-1:0];assign out_error=meta[TAG_W+1]|divider_error;
 assign out_q=out_error?21'd0:(meta[TAG_W]?21'h100000:{1'b0,fractional});
endmodule
