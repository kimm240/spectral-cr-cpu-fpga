#ifndef CR_Q20_DMA_PLAN_H
#define CR_Q20_DMA_PLAN_H
#include <stddef.h>
#include <stdint.h>
/* A conservative simple-DMA plan only: it does not program or reset HW.
 * input/output capacities and physical address regions must already exist.
 * Alignment must match the actual IP memory-mapped bus; min 8 bytes here. */
typedef struct {
 uint32_t input_address,input_bytes,output_address,output_bytes;
 uint32_t lane_mask;uint16_t frames,bands;uint8_t length_width,alignment;
} cr_q20_dma_plan;
int cr_q20_make_dma_plan(unsigned target_lanes,unsigned frames,unsigned bands,uint32_t lane_mask,const uint8_t *lanes,
 uint32_t input_address,size_t input_capacity,uint32_t output_address,size_t output_capacity,
 unsigned length_width,unsigned alignment,cr_q20_dma_plan *plan);
#endif
