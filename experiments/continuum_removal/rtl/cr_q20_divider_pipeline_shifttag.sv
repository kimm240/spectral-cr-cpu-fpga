`timescale 1ns/1ps
// Experimental standalone 20-stage Q1.20 restoring divider, fully stallable.
// Request: numerator < denominator, denominator != 0, both 42-bit unsigned.
// One accepted request per cycle when unstalled; result floor(num*2^20/den).
// Invalid requests return error=1, quotient=0. Metadata tag travels in order.
// Global output backpressure freezes the entire pipeline; reset drops all work.
module cr_q20_divider_pipeline #(parameter integer TAG_W=12)(
 input wire clk,input wire rst,
 input wire in_valid,output wire in_ready,
 input wire [41:0] in_num,input wire [41:0] in_den,input wire [TAG_W-1:0] in_tag,
 output wire out_valid,input wire out_ready,output wire [19:0] out_q,
 output wire [TAG_W-1:0] out_tag,output wire out_error
);
 reg [20:0] valid;reg [41:0] remainder[0:20],denominator[0:20];
 reg [19:0] quotient[0:20];reg [TAG_W-1:0] tag[0:20];reg error[0:20];
 wire step=~valid[20]|out_ready;
 assign in_ready=step;assign out_valid=valid[20];assign out_q=quotient[20];assign out_tag=tag[20];assign out_error=error[20];
 integer i;reg [42:0] shifted;reg [42:0] difference;
 always @(posedge clk)begin
  if(rst)valid<=0;
  else if(step)begin
   valid[0]<=in_valid;tag[0]<=in_tag;
   if(in_valid)begin
    denominator[0]<=in_den;remainder[0]<=in_num;quotient[0]<=0;error[0]<=(in_den==0||in_num>=in_den);
   end
   for(i=1;i<=20;i=i+1)begin
    valid[i]<=valid[i-1];tag[i]<=tag[i-1];
    if(valid[i-1])begin
     denominator[i]<=denominator[i-1];error[i]<=error[i-1];
     shifted={remainder[i-1],1'b0};
     difference=shifted-{1'b0,denominator[i-1]};
     if(error[i-1])begin remainder[i]<=0;quotient[i]<=0;end
     else if(shifted>={1'b0,denominator[i-1]})begin remainder[i]<=difference[41:0];quotient[i]<={quotient[i-1][18:0],1'b1};end
     else begin remainder[i]<=shifted[41:0];quotient[i]<={quotient[i-1][18:0],1'b0};end
    end
   end
  end
 end
endmodule
