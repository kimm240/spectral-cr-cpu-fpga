`timescale 1ns/1ps
// Experimental 64-bit compact input and output event packet. Status is emitted
// only after that lane's final output is consumed. No control bus, DMA, CPU
// binding or safe hardware abort; reset entire block on error.
module cr_q20_compact55_vector2_packet_experiment(
 input wire clk,rst,grid_we,input wire [7:0] grid_index,input wire [31:0] grid_x,output wire grid_ready,
 input wire start,output wire start_ready,output wire busy,output wire error,
 input wire s_valid,output wire s_ready,input wire [63:0] s_data,input wire [7:0] s_keep,input wire s_last,
 output wire m_valid,input wire m_ready,output wire [63:0] m_data,output wire m_last
);
 wire core_grid_ready,core_start_ready,core_busy,dv,dr;wire [63:0] dw;wire [3:0] done;wire [7:0] status;
 reg packet_open,locked,locked_data;reg [1:0] locked_lane;reg [3:0] pending;reg [1:0] saved_status[0:3];reg [2:0] sent;integer i,j;
 reg found;reg [1:0] selected;reg pick_data;
 assign grid_ready=core_grid_ready&&!packet_open;
 assign start_ready=core_start_ready&&!packet_open;
 assign busy=core_busy||packet_open;
 always @* begin
  found=0;selected=0;pick_data=0;
  if(locked)begin pick_data=locked_data;selected=locked_lane;found=locked_data?dv:pending[locked_lane];end
  else if(dv)begin found=1;pick_data=1;end
  else begin for(j=0;j<4;j=j+1)if(!found&&pending[j])begin found=1;selected=j;end end
 end
 assign m_valid=found;
 assign m_data=pick_data?dw:{1'b1,58'b0,1'b0,selected,saved_status[selected]};
 assign m_last=found&&!pick_data&&(sent==3);
 assign dr=found&&pick_data&&m_ready;
 wire status_fire=found&&!pick_data&&m_ready;
 wire [3:0] status_mask=status_fire?(4'b1<<selected):4'b0;
 cr_q20_compact55_vector2_experiment core(.clk(clk),.rst(rst),.grid_we(grid_we&&!packet_open),.grid_index(grid_index),.grid_x(grid_x),.grid_ready(core_grid_ready),
  .start(start&&start_ready),.start_ready(core_start_ready),.busy(core_busy),.error(error),
  .s_valid(s_valid),.s_ready(s_ready),.s_data(s_data),.s_keep(s_keep),.s_last(s_last),
  .m_valid(dv),.m_ready(dr),.m_data(dw),.done(done),.status(status));
 always @(posedge clk)begin
  if(rst)begin packet_open<=0;pending<=0;sent<=0;locked<=0;locked_data<=0;locked_lane<=0;for(i=0;i<4;i=i+1)saved_status[i]<=0;end
  else begin
   if(start&&start_ready)begin packet_open<=1;pending<=0;sent<=0;end
   else begin
    pending<=(pending&~status_mask)|done;
    for(i=0;i<4;i=i+1)if(done[i])saved_status[i]<=status[i*2+:2];
    if(status_fire)begin sent<=sent+1'b1;if(sent==3)packet_open<=0;end
   end
   if(m_valid)begin
    if(m_ready)locked<=0;
    else if(!locked)begin locked<=1;locked_data<=pick_data;locked_lane<=selected;end
   end
  end
 end
`ifndef SYNTHESIS
 always @(posedge clk)if(!rst&&locked&&!m_valid)$fatal(1,"packet selection withdrawn");
`endif
endmodule
