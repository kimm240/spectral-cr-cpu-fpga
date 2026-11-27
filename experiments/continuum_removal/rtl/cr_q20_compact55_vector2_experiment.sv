`timescale 1ns/1ps
// Experimental direct 4-lane 55-band packet input and two output slots.
// Not an AXI IP: status is sideband, no DMA, software binding or safe abort.
// Fixed lane order 0,1,2,3 in every word; errors require reset of whole block.
module cr_q20_compact55_vector2_experiment(
 input wire clk,rst,grid_we,input wire [7:0] grid_index,input wire [31:0] grid_x,output wire grid_ready,
 input wire start,output wire start_ready,output reg busy,output reg error,
 input wire s_valid,output wire s_ready,input wire [63:0] s_data,input wire [7:0] s_keep,input wire s_last,
 output wire m_valid,input wire m_ready,output wire [63:0] m_data,
 output wire [3:0] done,output wire [7:0] status
);
 reg [26:0] grid[0:54];reg [8:0] grid_count;reg [26:0] previous_x;reg [5:0] band;
 reg active;reg [3:0] seen_done;
 wire in_ready,in_valid,out_two,last0,last1;wire [1:0] lane0,lane1;wire [20:0] q0,q1;
 wire good=(s_keep==8'hff)&&(s_last==(band==54))&&(s_data[15:14]==0)&&(s_data[31:30]==1)&&(s_data[47:46]==2)&&(s_data[63:62]==3);
 assign grid_ready=!busy&&!error;
 assign start_ready=!busy&&!error&&(grid_count==55)&&!grid_we;
 assign s_ready=active&&!error&&in_ready;
 assign in_valid=active&&!error&&s_valid&&good;
 assign m_data={13'b0,out_two,(out_two?last1:1'b0),(out_two?{1'b0,lane1}:3'b0),(out_two?q1:21'b0),last0,{1'b0,lane0},q0};
 cr_q20_vector4_twodrain_experiment core(.clk(clk),.rst(rst),.start(start&&start_ready),.bands(9'd55),
  .in_valid(in_valid),.in_ready(in_ready),.in_x({5'b0,grid[band]}),
  .y0({2'b0,s_data[13:0]}),.y1({2'b0,s_data[29:16]}),.y2({2'b0,s_data[45:32]}),.y3({2'b0,s_data[61:48]}),
  .out_valid(m_valid),.out_ready(m_ready),.out_two(out_two),.lane0(lane0),.lane1(lane1),.q0(q0),.q1(q1),.last0(last0),.last1(last1),.done(done),.status(status));
 always @(posedge clk)begin
  if(rst)begin grid_count<=0;previous_x<=0;band<=0;active<=0;busy<=0;error<=0;seen_done<=0;end
  else begin
   if(grid_we&&grid_ready)begin
    if((grid_count==55?grid_index!=0:({1'b0,grid_index}!=grid_count))||(|grid_x[31:27])||((grid_count!=0&&grid_count!=55)&&(grid_x[26:0]<=previous_x)))error<=1;
    else begin grid[grid_index]<=grid_x[26:0];previous_x<=grid_x[26:0];if(grid_index==54)grid_count<=55;else grid_count<={1'b0,grid_index}+1'b1;end
   end
   if(start&&start_ready)begin band<=0;active<=1;busy<=1;seen_done<=0;end
   if(s_valid&&s_ready)begin
    if(!good)error<=1;
    else if(band==54)active<=0;
    else band<=band+1'b1;
   end
   if(busy)begin seen_done<=seen_done|done;if((seen_done|done)==4'hf)busy<=0;end
  end
 end
endmodule
