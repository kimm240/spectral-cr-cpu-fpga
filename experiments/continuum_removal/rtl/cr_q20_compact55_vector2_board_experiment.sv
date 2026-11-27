`timescale 1ns/1ps
// DMA simulation wrapper only; not yet a supported board IP.
module cr_q20_compact55_vector2_board_experiment(
 input wire clk,rst_n,
 input wire [7:0] awaddr,input wire awvalid,output wire awready,
 input wire [31:0] wdata,input wire [3:0] wstrb,input wire wvalid,output wire wready,
 output wire [1:0] bresp,output wire bvalid,input wire bready,
 input wire [7:0] araddr,input wire arvalid,output wire arready,
 output wire [31:0] rdata,output wire [1:0] rresp,output wire rvalid,input wire rready,
 input wire s_valid,output wire s_ready,input wire [63:0] s_data,input wire [7:0] s_keep,input wire s_last,
 output wire m_valid,input wire m_ready,output wire [63:0] m_data,output wire [7:0] m_keep,output wire m_last
);
 wire gw,gr,st,sr,busy,error;wire [7:0] gi;wire [31:0] gx;
 assign m_keep=8'hff;
 cr_q20_compact55_axil cfg(.clk(clk),.rst(~rst_n),.s_axi_awaddr(awaddr),.s_axi_awvalid(awvalid),.s_axi_awready(awready),.s_axi_wdata(wdata),.s_axi_wstrb(wstrb),.s_axi_wvalid(wvalid),.s_axi_wready(wready),.s_axi_bresp(bresp),.s_axi_bvalid(bvalid),.s_axi_bready(bready),.s_axi_araddr(araddr),.s_axi_arvalid(arvalid),.s_axi_arready(arready),.s_axi_rdata(rdata),.s_axi_rresp(rresp),.s_axi_rvalid(rvalid),.s_axi_rready(rready),.grid_we(gw),.grid_ready(gr),.grid_index(gi),.grid_x(gx),.start(st),.start_ready(sr),.busy(busy),.error(error));
 cr_q20_compact55_vector2_packet_experiment core(.clk(clk),.rst(~rst_n),.grid_we(gw),.grid_index(gi),.grid_x(gx),.grid_ready(gr),.start(st),.start_ready(sr),.busy(busy),.error(error),.s_valid(s_valid),.s_ready(s_ready),.s_data(s_data),.s_keep(s_keep),.s_last(s_last),.m_valid(m_valid),.m_ready(m_ready),.m_data(m_data),.m_last(m_last));
endmodule
