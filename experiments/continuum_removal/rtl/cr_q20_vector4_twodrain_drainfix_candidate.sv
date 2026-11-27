`timescale 1ns/1ps
// Experimental two-sample atomic output beat. One input sample per cycle.
// Each output slot has a lane tag; a slot must be discarded if its frame
// later reports an error. This is neither frame-atomic nor an AXI interface.
module cr_q20_vector4_twodrain_core #(parameter integer LANES=4, parameter integer LW=(LANES<=1?1:$clog2(LANES)))(
 input wire clk,input wire rst,input wire [8:0] bands,input wire [LANES-1:0] start,
 input wire in_valid,output wire in_ready,input wire [31:0] in_x,input wire [LANES*16-1:0] in_y,
 output wire [LANES-1:0] lane_in_ready,
 output reg out_valid,input wire out_ready,output reg out_two,
 output reg [LW-1:0] out_lane0,out_lane1,output reg [20:0] out_q0,out_q1,output reg out_last0,out_last1,
 output reg [LANES-1:0] done,output reg [LANES*2-1:0] status
);
 wire [LANES-1:0] iv,ir,ov,ol; reg [LANES-1:0] ordy;wire [LANES*21-1:0] q;
 wire [LANES-1:0] core_done;wire [LANES*2-1:0] core_status;
 reg [LANES-1:0] active,draining;reg [8:0] accepted[0:LANES-1],frame_bands[0:LANES-1];reg [1:0] saved_status[0:LANES-1];
 wire [LANES*32-1:0] xx;wire [LANES*16-1:0] yy;
 genvar i;generate for(i=0;i<LANES;i=i+1)begin: demux
  assign iv[i]=in_valid&&in_ready&&!draining[i];assign xx[i*32+:32]=in_x;assign yy[i*16+:16]=in_y[i*16+:16];
 end endgenerate
 assign lane_in_ready=(ir|draining)&active;assign in_ready=&lane_in_ready;
 cr_q20_normpipe_parallel #(.LANES(LANES)) cores(.clk(clk),.rst(rst),.bands(bands),.start(start),.in_valid(iv),.in_ready(ir),.in_x(xx),.in_y(yy),.out_valid(ov),.out_ready(ordy),.out_q20(q),.out_last(ol),.done(core_done),.status(core_status));
 // Keep accepting and discarding the remainder after an early input error.
 // start is legal only when the caller has no active frame on that lane.
 integer l;
 always @(posedge clk)begin
  if(rst)begin active<=0;draining<=0;done<=0;status<=0;for(l=0;l<LANES;l=l+1)begin accepted[l]<=0;frame_bands[l]<=0;saved_status[l]<=0;end end
  else begin
   done<=0;
   for(l=0;l<LANES;l=l+1)begin
    if(start[l]&&!active[l])begin active[l]<=1;draining[l]<=0;accepted[l]<=0;frame_bands[l]<=bands;saved_status[l]<=0;end
    if(in_valid&&in_ready)begin
     accepted[l]<=accepted[l]+1'b1;
     if(draining[l]&&accepted[l]==frame_bands[l]-1)begin active[l]<=0;draining[l]<=0;status[l*2+:2]<=saved_status[l];done[l]<=1;end
    end
    if(core_done[l])begin
     if(core_status[l*2+:2]!=0&&frame_bands[l]>=2&&frame_bands[l]<=256&&accepted[l]<frame_bands[l])begin draining[l]<=1;saved_status[l]<=core_status[l*2+:2];end
     else begin active[l]<=0;draining[l]<=0;status[l*2+:2]<=core_status[l*2+:2];done[l]<=1;end
    end
   end
  end
 end
 reg [LW-1:0] rr,held0,held1;reg held,held_two;integer off,candidate;reg found0,found1;reg [LW-1:0] sel0,sel1;
 always @* begin
  sel0=0;sel1=0;found0=0;found1=0;
  if(held)begin sel0=held0;sel1=held1;found0=ov[held0];found1=held_two&&ov[held1];end
  else begin
   for(off=0;off<LANES;off=off+1)begin
    candidate=rr+off;if(candidate>=LANES)candidate=candidate-LANES;
    if(ov[candidate])begin
     if(!found0)begin found0=1;sel0=candidate;end
     else if(!found1)begin found1=1;sel1=candidate;end
    end
   end
  end
  ordy=0;out_valid=found0;out_two=found1;out_lane0=sel0;out_lane1=sel1;out_q0=0;out_q1=0;out_last0=0;out_last1=0;
  if(found0)begin out_q0=q[sel0*21+:21];out_last0=ol[sel0];ordy[sel0]=out_ready;end
  if(found1)begin out_q1=q[sel1*21+:21];out_last1=ol[sel1];ordy[sel1]=out_ready;end
 end
 always @(posedge clk)begin
  if(rst)begin rr<=0;held<=0;held_two<=0;held0<=0;held1<=0;end
  else if(out_valid)begin
   if(out_ready)begin held<=0;if(out_two)begin if(sel1==LANES-1)rr<=0;else rr<=sel1+1'b1;end else begin if(sel0==LANES-1)rr<=0;else rr<=sel0+1'b1;end end
   else if(!held)begin held<=1;held0<=sel0;held1<=sel1;held_two<=out_two;end
  end
 end
`ifndef SYNTHESIS
 initial if(LANES<1||LANES>8)$fatal(1,"LANES must be 1..8");
 always @(posedge clk)if(!rst&&(|(start&active)))$fatal(1,"start while lane active");
 always @(posedge clk)if(!rst&&held&&(!ov[held0]||(held_two&&!ov[held1])))$fatal(1,"held output withdrawn");
`endif
endmodule
