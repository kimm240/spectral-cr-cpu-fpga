#ifndef CR_Q20_VECTOR55_SPLIT_H
#define CR_Q20_VECTOR55_SPLIT_H
#include "cr_q20_compact55_split.h"
/* Same buffer ownership rules as compact55_split. The vector core has a
 * single control interface; this API must not access the legacy core. */
typedef cr_q20_compact55_split cr_q20_vector55_split;
int cr_q20_vector55_start(cr_q20_vector55_split *,const cr_q20_dma_ops *,const cr_q20_compact_cfg_ops *,const cr_q20_dma_plan *,void *,void *,unsigned);
int cr_q20_vector55_finish(cr_q20_vector55_split *,uint32_t *);
#endif
