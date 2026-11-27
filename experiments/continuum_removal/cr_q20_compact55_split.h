#ifndef CR_Q20_COMPACT55_SPLIT_H
#define CR_Q20_COMPACT55_SPLIT_H
#include "cr_q20_compact55_transaction.h"
/* State must start zeroed; one caller owns the engine and both buffers.
 * Keep ops/cfg, contexts, input and output alive and immutable until finish.
 * A different disjoint buffer may be prepared while active. Abort/quiescence
 * and cache correctness depend on platform callbacks, not this API. */
typedef struct { const cr_q20_dma_ops *ops; const cr_q20_compact_cfg_ops *cfg; cr_q20_dma_plan plan; void *output; unsigned limit; int active; } cr_q20_compact55_split;
int cr_q20_compact55_start(cr_q20_compact55_split *s,const cr_q20_dma_ops *ops,const cr_q20_compact_cfg_ops *cfg,const cr_q20_dma_plan *plan,void *input,void *output,unsigned limit);
int cr_q20_compact55_finish(cr_q20_compact55_split *s,uint32_t *actual);
#endif
