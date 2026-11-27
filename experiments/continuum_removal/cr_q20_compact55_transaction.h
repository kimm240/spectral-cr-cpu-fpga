#ifndef CR_Q20_COMPACT55_TRANSACTION_H
#define CR_Q20_COMPACT55_TRANSACTION_H
#include "cr_q20_compact_transaction.h"
/* The adapter exposes status/index/wavelength/start at offsets 0/4/8/12.
 * Callbacks must report I/O failures; once DMA starts, failures are fail-stop
 * unless abort independently quiesces the entire device and interconnect. */
int cr_q20_compact55_load_grid(const cr_q20_compact_cfg_ops *cfg,const uint32_t *grid,unsigned count);
int cr_q20_run_compact55_batch(const cr_q20_dma_ops *ops,const cr_q20_compact_cfg_ops *cfg,const cr_q20_dma_plan *plan,void *input_cpu,void *output_cpu,unsigned poll_limit,uint32_t *actual_bytes);
#endif
