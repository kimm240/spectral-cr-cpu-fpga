`timescale 1ns/1ps
// Compact adapter control, separate AXI-Lite slave from CR core.
// 00 read status {error,busy,start_ready,grid_ready} in bits 3:0.
// 04 grid index (0..54); 08 wavelength (27-bit) commits that index;
// 0c write 1 starts a configured four-lane batch. Full-word writes only.
// Grid sequence and monotonicity are checked by the adapter; an invalid
// wavelength sequence latches adapter error, requiring a coordinated reset.
// A successful write response does not clear or recover a latched error.
module cr_q20_compact55_axil(
 input wire clk,rst,
 input wire [7:0] s_axi_awaddr,input wire s_axi_awvalid,output wire s_axi_awready,
 input wire [31:0] s_axi_wdata,input wire [3:0] s_axi_wstrb,input wire s_axi_wvalid,output wire s_axi_wready,
 output reg [1:0] s_axi_bresp,output reg s_axi_bvalid,input wire s_axi_bready,
 input wire [7:0] s_axi_araddr,input wire s_axi_arvalid,output wire s_axi_arready,
 output reg [31:0] s_axi_rdata,output reg [1:0] s_axi_rresp,output reg s_axi_rvalid,input wire s_axi_rready,
 output reg grid_we,input wire grid_ready,output reg [7:0] grid_index,output reg [31:0] grid_x,
 output reg start,input wire start_ready,input wire busy,input wire error
);
 reg aw_pending,w_pending;reg [7:0] aw_reg,index_reg;reg [31:0] wd_reg;reg [3:0] ws_reg;
 assign s_axi_awready=!aw_pending&&!s_axi_bvalid;
 assign s_axi_wready=!w_pending&&!s_axi_bvalid;
 assign s_axi_arready=!s_axi_rvalid;
 always @(posedge clk)begin
  if(rst)begin aw_pending<=0;w_pending<=0;aw_reg<=0;index_reg<=0;wd_reg<=0;ws_reg<=0;s_axi_bresp<=0;s_axi_bvalid<=0;s_axi_rdata<=0;s_axi_rresp<=0;s_axi_rvalid<=0;grid_we<=0;grid_index<=0;grid_x<=0;start<=0;end
  else begin
   grid_we<=0;start<=0;
   if(s_axi_awvalid&&s_axi_awready)begin aw_pending<=1;aw_reg<=s_axi_awaddr;end
   if(s_axi_wvalid&&s_axi_wready)begin w_pending<=1;wd_reg<=s_axi_wdata;ws_reg<=s_axi_wstrb;end
   if(s_axi_bvalid&&s_axi_bready)s_axi_bvalid<=0;
   if(aw_pending&&w_pending&&!s_axi_bvalid)begin
    aw_pending<=0;w_pending<=0;s_axi_bvalid<=1;s_axi_bresp<=0;
    if(ws_reg!=4'hf)s_axi_bresp<=2;
    else case(aw_reg)
     8'h04:if(wd_reg>54||busy||error)s_axi_bresp<=2;else index_reg<=wd_reg[7:0];
     8'h08:if(!grid_ready||error||wd_reg[31:27]!=0)s_axi_bresp<=2;else begin grid_index<=index_reg;grid_x<=wd_reg;grid_we<=1;end
     8'h0c:if(wd_reg!=1||!start_ready||error)s_axi_bresp<=2;else start<=1;
     default:s_axi_bresp<=2;
    endcase
   end
   if(s_axi_arvalid&&s_axi_arready)begin
    s_axi_rvalid<=1;s_axi_rresp<=0;
    case(s_axi_araddr)
     8'h00:s_axi_rdata<={28'b0,error,busy,start_ready,grid_ready};
     8'h04:s_axi_rdata<={24'b0,index_reg};
     default:begin s_axi_rdata<=0;s_axi_rresp<=2;end
    endcase
   end else if(s_axi_rvalid&&s_axi_rready)s_axi_rvalid<=0;
  end
 end
endmodule
