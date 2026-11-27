#ifndef CR_Q20_COMPACT55_DMA_PLAN_H
#define CR_Q20_COMPACT55_DMA_PLAN_H
#include "cr_q20_dma_plan.h"
/* Fixed 4x55 protocol. Capacities are in bytes; normal DMA address ownership,
 * mapping, cache maintenance and error recovery are caller responsibilities. */
int cr_q20_make_compact55_dma_plan(uint32_t in,size_t in_capacity,uint32_t out,size_t out_capacity,unsigned length_width,unsigned alignment,cr_q20_dma_plan *plan);
#endif
