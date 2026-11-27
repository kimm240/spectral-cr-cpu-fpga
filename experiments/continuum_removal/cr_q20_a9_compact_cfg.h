#ifndef CR_Q20_A9_COMPACT_CFG_H
#define CR_Q20_A9_COMPACT_CFG_H
#include "cr_q20_compact_transaction.h"
#include "cr_q20_a9_noncache.h"
/* Initialize and verify the standard noncache platform against the compact
 * plan first; sidecar 0x40000800 lies within its checked device section. */
cr_q20_compact_cfg_ops cr_q20_a9_compact_cfg_ops(cr_q20_a9_noncache *platform);
#endif
