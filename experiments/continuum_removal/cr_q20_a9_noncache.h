#ifndef CR_Q20_A9_NONCACHE_H
#define CR_Q20_A9_NONCACHE_H
#include "cr_q20_dma_transaction.h"
#include <stdint.h>

/* Experimental bare-metal single-owner binding for the v6 address map. Caller
 * must reserve both identity-mapped DDR regions, exclude cached aliases and
 * other CPU/device writers, initialize DDR/PL and verify the loaded bitstream.
 * It deliberately poisons itself on failure: abort does not reset hardware.
 * Never reinitialize or replace this context after abort until an independently
 * verified external reset and fabric-quiescence procedure has completed. */
typedef struct {uint32_t input_addr,input_size,output_addr,output_size;int poisoned;} cr_q20_a9_noncache;
/* Testable ARM short-descriptor predicate; this alone cannot prove absence of
 * aliases, valid DRAM, memory ownership or coherent prior contents. */
int cr_q20_a9_section_identity_noncache(uint32_t descriptor,uint32_t va);
/* Privileged mode, accessible identity-mapped L1 table, short descriptors,
 * TTBCR.N=0, MMU enabled, identity-mapped normal noncacheable DMA sections,
 * and device/strongly-ordered MMIO sections are required. */
int cr_q20_a9_noncache_init(cr_q20_a9_noncache *ctx,const cr_q20_dma_plan *plan);
cr_q20_dma_ops cr_q20_a9_noncache_ops(cr_q20_a9_noncache *ctx);
#endif
