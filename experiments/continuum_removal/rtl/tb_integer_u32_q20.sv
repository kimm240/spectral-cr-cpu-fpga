`timescale 1ns/1ps
`ifndef CR_RTL_MODULE
`define CR_RTL_MODULE cr_integer_u32_q20
`endif
module tb_integer_u32_q20;
 parameter integer U=4, STALL=1;
 reg clk=0;always #5 clk=~clk;
 reg rst=1,start=0,iv=0,ordy=0;reg [8:0] bands;reg [31:0] ix;reg [15:0] iy;
 wire ir,ov,last,done;wire [20:0] q;wire [1:0] status;
 `CR_RTL_MODULE #(.DIV_UNROLL(U)) dut(.clk(clk),.rst(rst),.start(start),.bands(bands),.in_valid(iv),.in_ready(ir),.in_x(ix),.in_y(iy),.out_valid(ov),.out_ready(ordy),.out_q20(q),.out_last(last),.done(done),.status(status));
 reg [31:0] xm[0:255];reg [15:0] ym[0:255];reg [20:0] expected[0:255];
 reg held=0;reg [20:0] held_q;reg held_last;integer cycles=0,active_cycles=0,total_cycles=0,real_cycles=0;
 reg measuring=0;integer ph_load=0,ph_hull=0,ph_norm=0,ph_div=0,ph_output=0,ph_other=0,ph_output_wait=0;
 integer fd,rc,total,c,n,j,seen=0,errors=0;reg [1023:0] filename;
 always @(negedge clk)begin
  if(rst)ordy<=0;else begin cycles<=cycles+1;ordy<=(!STALL || ((cycles%7)!=0 && (cycles%11)!=0));end
 end
 always @(posedge clk)if(!rst)begin
  if(measuring && c<64)begin
   case(dut.state)
    1:ph_load=ph_load+1;
    2,3,4,5,6:ph_hull=ph_hull+1;
    7,8,9,10,11:ph_norm=ph_norm+1;
    12:ph_div=ph_div+1;
    13:begin ph_output=ph_output+1;if(!ordy)ph_output_wait=ph_output_wait+1;end
    default:ph_other=ph_other+1;
   endcase
  end
  if(held && (!ov || q!==held_q || last!==held_last))begin $display("STALL_STABILITY_FAIL case=%0d",c);errors=errors+1;end
  held<=ov&&!ordy;
  if(ov&&!ordy)begin held_q<=q;held_last<=last;end
  if(ov&&ordy)begin
   if(seen>=n||q!==expected[seen]||last!==(seen==n-1))begin
    if(errors<10)$display("OUTPUT_FAIL case=%0d i=%0d got=%h expected=%h last=%b",c,seen,q,expected[seen],last);
    errors=errors+1;
   end
   seen=seen+1;
  end
 end
 initial begin
  if(!$value$plusargs("fixture=%s",filename))$fatal(1,"fixture missing");
  fd=$fopen(filename,"r");if(!fd)$fatal(1,"fixture open failed");
  rc=$fscanf(fd,"%d\n",total);if(rc!=1)$fatal(1,"case count missing");
  repeat(4)@(negedge clk);rst=0;
  for(c=0;c<total;c=c+1)begin
   rc=$fscanf(fd,"%d\n",n);if(rc!=1||n<2||n>256)$fatal(1,"bad n");
   for(j=0;j<n;j=j+1)begin rc=$fscanf(fd,"%h %h %h\n",xm[j],ym[j],expected[j]);if(rc!=3)$fatal(1,"bad vector");end
   @(negedge clk);bands=n;seen=0;start=1;measuring=1;active_cycles=cycles;
   @(negedge clk);start=0;j=0;
   while(j<n)begin
    @(negedge clk);iv=(!STALL || (cycles%5)!=0);ix=xm[j];iy=ym[j];
    @(posedge clk);if(ir&&iv)j=j+1;
   end
   @(negedge clk);iv=0;
   @(posedge done);@(negedge clk);measuring=0;
   if(status!==0||seen!=n)begin $display("STATUS_FAIL c=%0d status=%0d seen=%0d n=%0d",c,status,seen,n);errors=errors+1;end
   total_cycles=total_cycles+cycles-active_cycles;
   if(c<64)real_cycles=real_cycles+cycles-active_cycles;
  end
  $fclose(fd);if(errors)$fatal(1,"FAIL errors=%0d",errors);
  $display("PHASE load=%0d hull=%0d norm=%0d div=%0d output=%0d output_wait=%0d other=%0d",ph_load,ph_hull,ph_norm,ph_div,ph_output,ph_output_wait,ph_other);
  $display("PASS U=%0d stall=%0d cases=%0d active_cycles=%0d real64_cycles=%0d",U,STALL,total,total_cycles,real_cycles);$finish;
 end
 initial begin #100000000;$fatal(1,"TIMEOUT");end
endmodule
