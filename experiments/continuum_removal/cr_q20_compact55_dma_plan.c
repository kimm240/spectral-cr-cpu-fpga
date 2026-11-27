#include "cr_q20_compact55_dma_plan.h"
int cr_q20_make_compact55_dma_plan(uint32_t in,size_t in_capacity,uint32_t out,size_t out_capacity,unsigned width,unsigned align,cr_q20_dma_plan *p){
 const uint32_t tx=440u,rx=1792u;
 if(!p||width<8||width>26||align<8||align>128||(align&(align-1))||(in&(align-1))||(out&(align-1))||in_capacity<tx||out_capacity<rx)return -1;
 if(tx>((1u<<width)-1u)||rx>((1u<<width)-1u))return -1;
 uint64_t ie=(uint64_t)in+tx,oe=(uint64_t)out+rx;
 if(ie>UINT64_C(0x100000000)||oe>UINT64_C(0x100000000)||((uint64_t)in<oe&&(uint64_t)out<ie))return -1;
 p->input_address=in;p->input_bytes=tx;p->output_address=out;p->output_bytes=rx;p->lane_mask=15;p->frames=4;p->bands=55;p->length_width=(uint8_t)width;p->alignment=(uint8_t)align;return 0;
}
