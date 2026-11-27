`timescale 1ns/1ps
// 10-stage radix-4 divider: 1D, 2D, 3D comparisons are parallel.
// Same numerical and global-stall contract as the reference 20-stage core.
module cr_q20_divider_pipeline #(parameter integer TAG_W=12)(
 input wire clk,input wire rst,input wire in_valid,output wire in_ready,
 input wire [41:0] in_num,input wire [41:0] in_den,input wire [TAG_W-1:0] in_tag,
 output wire out_valid,input wire out_ready,output wire [19:0] out_q,
 output wire [TAG_W-1:0] out_tag,output wire out_error
);
 reg [10:0] valid;reg [41:0] remainder[0:10],denominator[0:10];reg [43:0] triple[0:10];
 reg [19:0] quotient[0:10];reg [TAG_W-1:0] tag[0:10];reg error[0:10];
 wire step=~valid[10]|out_ready;
 assign in_ready=step;assign out_valid=valid[10];assign out_q=quotient[10];assign out_tag=tag[10];assign out_error=error[10];
 integer i;reg [43:0] shifted,twice;reg [44:0] diff1,diff2,diff3;
 always @(posedge clk)begin
  if(rst)valid<=0;
  else if(step)begin
   valid[0]<=in_valid;tag[0]<=in_tag;
   if(in_valid)begin
    denominator[0]<=in_den;triple[0]<={2'b0,in_den}+{1'b0,in_den,1'b0};
    remainder[0]<=in_num;quotient[0]<=0;error[0]<=(in_den==0||in_num>=in_den);
   end
   for(i=1;i<=10;i=i+1)begin
    valid[i]<=valid[i-1];tag[i]<=tag[i-1];
    if(valid[i-1])begin
     denominator[i]<=denominator[i-1];triple[i]<=triple[i-1];error[i]<=error[i-1];
     shifted={remainder[i-1],2'b0};twice={1'b0,denominator[i-1],1'b0};
     diff1={1'b0,shifted}-{3'b0,denominator[i-1]};diff2={1'b0,shifted}-{1'b0,twice};diff3={1'b0,shifted}-{1'b0,triple[i-1]};
     if(error[i-1])begin remainder[i]<=0;quotient[i]<=0;end
     else if(!diff3[44])begin remainder[i]<=diff3[41:0];quotient[i]<={quotient[i-1][17:0],2'd3};end
     else if(!diff2[44])begin remainder[i]<=diff2[41:0];quotient[i]<={quotient[i-1][17:0],2'd2};end
     else if(!diff1[44])begin remainder[i]<=diff1[41:0];quotient[i]<={quotient[i-1][17:0],2'd1};end
     else begin remainder[i]<=shifted[41:0];quotient[i]<={quotient[i-1][17:0],2'd0};end
    end
   end
  end
 end
endmodule
