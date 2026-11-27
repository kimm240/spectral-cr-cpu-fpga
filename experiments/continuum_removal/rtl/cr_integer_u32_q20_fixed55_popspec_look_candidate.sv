`timescale 1ns/1ps
// Experimental 55-band-max specialized integer CR, Q1.20 output. One spectrum per invocation.
// Explicitly rejects bands > 55; do not substitute for the general 256-band core.
// Exact restricted domain: x < 2^27, y < 2^14; invalid high bits return status 1.
// out_* is ready/valid; ignore the entire spectrum if status != 0.
// Experimental streaming normalization: DIV_UNROLL is unused (legacy TB ABI).
// A zero denominator sets status=2 but still emits all samples; the consumer
// must discard the whole frame on any nonzero status at done.
module cr_integer_u32_q20_narrow_normpipe_hullnormfuse #(parameter integer DIV_UNROLL=1) (
 input wire clk, input wire rst,
 input wire start, input wire [8:0] bands,
 input wire in_valid, output wire in_ready, input wire [31:0] in_x, input wire [15:0] in_y,
 output wire out_valid, input wire out_ready, output wire [20:0] out_q20, output wire out_last,
 output reg done, output reg [1:0] status
);
 localparam IDLE=0, LOAD=1, HULL=2, HULL_COORD=3, HULL_PROD=4, HULL_DECIDE=5, HULL_PUSH=6, SEG=7, READ_COORD=8, CALC=9, WAIT_NEXT=10, EVAL=11, DIVIDE=12, OUTPUT=13, FINISH=14, DRAIN=15;
 // State is also observed by the separate normalizer input-valid port.
 // Preserve its encoding: native Yosys 0.9 FSM recoding otherwise produced
 // an undriven constant-x normalizer valid input in the mapped netlist.
 (* fsm_encoding = "none" *) reg [3:0] state;
 reg [26:0] xx [0:54]; reg [13:0] yy [0:54]; reg [5:0] stack [0:54];
 reg [5:0] nb,load_i,hull_i,hcount,segment,out_i; reg load_done; reg [26:0] prev_x;
 reg [41:0] denominator,remainder; reg [19:0] quotient; reg [4:0] bit_i;reg [20:0] q_result;
 reg [5:0] ha,hb,sa,sb;
 reg [26:0] current_x, previous_x; reg [13:0] current_y, previous_y;
 reg [26:0] base_x; reg [13:0] base_y;
 wire [5:0] next_hull_index=hull_i+6'd1;
 reg [26:0] hxa,hxb,hxi,top_x;reg [13:0] top_y;reg [13:0] hya,hyb,hyi;reg signed [42:0] prod_a_reg,prod_b_reg;
 reg [26:0] xa_reg,xb_reg,xi_reg;reg [13:0] ya_reg,yb_reg,yi_reg;reg [40:0] numerator_reg,na_reg,nb_reg;
 wire signed [27:0] dx_a=$signed({1'b0,hxb})-$signed({1'b0,hxa});
 wire signed [27:0] dx_b=$signed({1'b0,hxi})-$signed({1'b0,hxb});
 wire signed [14:0] dy_a=$signed({1'b0,hyi})-$signed({1'b0,hyb});
 wire signed [14:0] dy_b=$signed({1'b0,hyb})-$signed({1'b0,hya});
 wire signed [42:0] prod_a=dx_a*dy_a,prod_b=dy_b*dx_b;
 wire signed [43:0] orient=$signed({prod_a[42],prod_a})-$signed({prod_b[42],prod_b});
 wire [26:0] span=xb_reg-xa_reg, left=xb_reg-xi_reg, right=xi_reg-xa_reg;
 wire [40:0] na=ya_reg*left,nbb=yb_reg*right,numer=yi_reg*span;
 wire [41:0] denom_w={1'b0,na}+{1'b0,nbb};
 // Combine coordinate reads and product calculation in one cycle.
 wire [26:0] shared_xa=base_x;
 wire [13:0] shared_ya=base_y;
 wire signed [27:0] direct_dx_a=$signed({1'b0,top_x})-$signed({1'b0,shared_xa});
 wire signed [27:0] direct_dx_b=$signed({1'b0,current_x})-$signed({1'b0,top_x});
 wire signed [14:0] direct_dy_a=$signed({1'b0,current_y})-$signed({1'b0,top_y});
 wire signed [14:0] direct_dy_b=$signed({1'b0,top_y})-$signed({1'b0,shared_ya});
 wire signed [42:0] direct_prod_a=direct_dx_a*direct_dy_a, direct_prod_b=direct_dy_b*direct_dx_b;
 // Speculative pop recheck. Results are committed only when a prior pop
 // leaves at least two stack elements; other indices are ignored.
 reg [26:0] spec_x; reg [13:0] spec_y;
 wire signed [27:0] spec_dx_a=$signed({1'b0,hxa})-$signed({1'b0,spec_x});
 wire signed [27:0] spec_dx_b=$signed({1'b0,current_x})-$signed({1'b0,hxa});
 wire signed [14:0] spec_dy_a=$signed({1'b0,current_y})-$signed({1'b0,hya});
 wire signed [14:0] spec_dy_b=$signed({1'b0,hya})-$signed({1'b0,spec_y});
 wire signed [42:0] spec_prod_a=spec_dx_a*spec_dy_a,spec_prod_b=spec_dy_b*spec_dx_b;
 wire [41:0] rem_chain [0:DIV_UNROLL];wire [19:0] q_chain [0:DIV_UNROLL];
 assign rem_chain[0]=remainder;assign q_chain[0]=quotient;
 genvar u;generate for(u=0;u<DIV_UNROLL;u=u+1)begin: unrolled_div
  wire [42:0] shifted={rem_chain[u],1'b0};
  wire [43:0] delta={1'b0,shifted}-{2'b0,denominator};
  wire ge=~delta[43];
  wire [42:0] diff=ge?delta[42:0]:shifted;
  assign rem_chain[u+1]=diff[41:0];assign q_chain[u+1]={q_chain[u][18:0],ge};
 end endgenerate
 wire norm_ready,norm_valid,norm_error;wire [20:0] norm_q;wire [8:0] norm_tag;
 // Three elastic stages break the RAM->difference->multiply->sum->compare
 // path while preserving one issue per cycle and ready/valid backpressure.
 reg v0,v1,v2;reg [26:0] p_span,p_left,p_right;reg [13:0] p_ya,p_yb,p_yi;
 reg [40:0] p_num,p_na,p_nb;reg [41:0] p2_num,p2_den;reg [8:0] tag0,tag1,tag2;
 wire r2=!v2||norm_ready;wire r1=!v1||r2;wire issue_ready=!v0||r1;
 always @(posedge clk)begin
  if(rst)begin v0<=0;v1<=0;v2<=0;end
  else begin
   if(issue_ready)begin
    v0<=(state==READ_COORD);
    if(state==READ_COORD)begin
     p_span<=xx[sb]-xx[sa];p_left<=xx[sb]-xx[out_i];p_right<=xx[out_i]-xx[sa];
     p_ya<=yy[sa];p_yb<=yy[sb];p_yi<=yy[out_i];tag0<=out_i;
    end
   end
   if(r1)begin
    v1<=v0;
    if(v0)begin p_num<=p_yi*p_span;p_na<=p_ya*p_left;p_nb<=p_yb*p_right;tag1<=tag0;end
   end
   if(r2)begin
    v2<=v1;
    if(v1)begin p2_num<={1'b0,p_num};p2_den<={1'b0,p_na}+{1'b0,p_nb};tag2<=tag1;end
   end
  end
 end
 cr_q20_normalize_stream #(.TAG_W(9)) norm(.clk(clk),.rst(rst),.in_valid(v2),.in_ready(norm_ready),
  .in_num(p2_num),.in_den(p2_den),.in_tag(tag2),.out_valid(norm_valid),.out_ready(out_ready),
  .out_q(norm_q),.out_tag(norm_tag),.out_error(norm_error));
 assign in_ready=!load_done && (state==LOAD || state==HULL || state==HULL_COORD || state==HULL_PROD || state==HULL_DECIDE || state==HULL_PUSH || state==WAIT_NEXT);assign out_valid=norm_valid;assign out_q20=norm_q;assign out_last=(norm_tag==nb-1);
 always @(posedge clk) begin
  if(rst)begin state<=IDLE;done<=0;status<=0;load_done<=1;end
  else begin done<=0;
   if(norm_valid&&out_ready&&norm_error)status<=2;
   if(in_valid && in_ready && ((|in_x[31:27]) || (|in_y[15:14]) || (load_i!=0 && in_x[26:0]<=prev_x))) begin
    status<=1;state<=FINISH;load_done<=1;
   end else begin
    if(in_valid && in_ready)begin
     xx[load_i]<=in_x[26:0];yy[load_i]<=in_y[13:0];prev_x<=in_x[26:0];
     load_i<=load_i+1'b1;if(load_i==nb-1)load_done<=1;
     if(load_i==0)begin current_x<=in_x[26:0];current_y<=in_y[13:0];end
    end
   case(state)
    IDLE: if(start)begin status<=0;if(bands<2||bands>55)begin status<=1;load_done<=1;state<=FINISH;end else begin nb<=bands;load_i<=0;load_done<=0;hull_i<=0;hcount<=0;state<=LOAD;end end
    LOAD: if(in_valid && in_ready)state<=HULL_PUSH;
    HULL: begin
      hxa<=base_x;hya<=base_y;hxb<=top_x;hyb<=top_y;
      hxi<=current_x;hyi<=current_y;prod_a_reg<=direct_prod_a;prod_b_reg<=direct_prod_b;state<=HULL_DECIDE;
    end
    // Split coordinate RAM read, product generation, and comparison.
    HULL_COORD: begin
      if(hcount>2)begin spec_x<=xx[stack[hcount-3]];spec_y<=yy[stack[hcount-3]];end
      hxa<=base_x;hya<=base_y;hxb<=top_x;hyb<=top_y;
      hxi<=current_x;hyi<=current_y;prod_a_reg<=direct_prod_a;prod_b_reg<=direct_prod_b;state<=HULL_DECIDE;
    end
    HULL_PROD: begin prod_a_reg<=prod_a;prod_b_reg<=prod_b;state<=HULL_DECIDE;end
    // Bypass the HULL dispatch state when the next transition is known.
    HULL_DECIDE: if(prod_a_reg>=prod_b_reg)begin
      hcount<=hcount-1'b1;top_x<=hxa;top_y<=hya;
      if(hcount>2)begin
       if(hcount>3)begin spec_x<=xx[stack[hcount-4]];spec_y<=yy[stack[hcount-4]];end
       hxa<=spec_x;hya<=spec_y;hxb<=hxa;hyb<=hya;hxi<=current_x;hyi<=current_y;
       prod_a_reg<=spec_prod_a;prod_b_reg<=spec_prod_b;state<=HULL_DECIDE;
      end
      else state<=HULL_PUSH;
    end else begin
      stack[hcount]<=hull_i;hcount<=hcount+1'b1;top_x<=hxi;top_y<=hyi;
      if(hull_i==nb-1)begin segment<=0;out_i<=0;state<=SEG;end
      else begin previous_x<=top_x;previous_y<=top_y;base_x<=top_x;base_y<=top_y;
       if({1'b0,next_hull_index}<load_i)begin hull_i<=hull_i+1'b1;current_x<=xx[next_hull_index];current_y<=yy[next_hull_index];state<=HULL_COORD;end
       else state<=WAIT_NEXT;
      end
    end
    HULL_PUSH: begin
      stack[hcount]<=hull_i;hcount<=hcount+1'b1;top_x<=current_x;top_y<=current_y;
      if(hull_i==nb-1)begin segment<=0;out_i<=0;state<=SEG;end
      else begin previous_x<=top_x;previous_y<=top_y;base_x<=top_x;base_y<=top_y;
       if({1'b0,next_hull_index}<load_i)begin hull_i<=hull_i+1'b1;current_x<=xx[next_hull_index];current_y<=yy[next_hull_index];
        if(hcount==0)state<=HULL_PUSH;else state<=HULL_COORD;
       end else state<=WAIT_NEXT;
      end
    end
    SEG: if(out_i>{1'b0,stack[segment+1]})segment<=segment+1'b1;else begin sa<=stack[segment];sb<=stack[segment+1];state<=READ_COORD;end
    // Experimental issue directly from coordinate RAM; combinational timing is unproven.
    READ_COORD: if(issue_ready) begin
      if(out_i==nb-1)state<=DRAIN;
      else begin
        out_i<=out_i+1'b1;
        if(out_i=={1'b0,sb})begin
          segment<=segment+1'b1;
          sa<=sb;
          sb<=stack[segment+2];
        end
        state<=READ_COORD;
      end
    end
    // Calculate and classify the rational value in one cycle.
    CALC: if(norm_ready)begin
      if(out_i==nb-1)state<=DRAIN;
      else begin out_i<=out_i+1'b1;if(out_i<{1'b0,sb})state<=READ_COORD;else state<=SEG;end
    end
    WAIT_NEXT: if({1'b0,next_hull_index}<load_i)begin
      base_x<=previous_x;base_y<=previous_y;
      hull_i<=hull_i+1'b1;current_x<=xx[next_hull_index];current_y<=yy[next_hull_index];
      if(hcount==1)state<=HULL_PUSH;else state<=HULL_COORD;
    end
    EVAL: begin
      if(denominator==0)begin status<=2;state<=FINISH;end
      else if({1'b0,numerator_reg}>=denominator)begin q_result<=21'h100000;state<=OUTPUT;end
      else begin remainder<={1'b0,numerator_reg};quotient<=0;bit_i<=0;state<=DIVIDE;end
    end
    DIVIDE: begin remainder<=rem_chain[DIV_UNROLL];quotient<=q_chain[DIV_UNROLL];
      if(bit_i==(20/DIV_UNROLL)-1)begin q_result<={1'b0,q_chain[DIV_UNROLL]};state<=OUTPUT;end else bit_i<=bit_i+1'b1;
    end
    OUTPUT: if(out_ready)begin if(out_i==nb-1)state<=FINISH;else begin out_i<=out_i+1'b1;if(out_i<{1'b0,sb})state<=READ_COORD;else state<=SEG;end end
    DRAIN: if(norm_valid&&out_ready&&out_last)begin done<=1;state<=IDLE;end
    FINISH: begin done<=1;state<=IDLE;end
    default: begin status<=3;state<=FINISH;end
   endcase
   end
  end
 end
endmodule
