#include "cr_q20_a9_compact_cfg.h"
#include <stdint.h>
#define COMPACT_BASE UINT32_C(0x40000000)
static int valid(uint32_t off){return off==0||off==4||off==8||off==12;}
static int read32(void *p,uint32_t off,uint32_t *v){cr_q20_a9_noncache *c=p;if(!c||c->poisoned||!v||!valid(off))return -1;
#if defined(__arm__)
 __asm__ volatile("dsb sy":::"memory");*v=*(volatile uint32_t *)(uintptr_t)(COMPACT_BASE+off);__asm__ volatile("dsb sy":::"memory");return 0;
#else
 (void)off;return -1;
#endif
}
static int write32(void *p,uint32_t off,uint32_t v){cr_q20_a9_noncache *c=p;if(!c||c->poisoned||!valid(off)||off==0)return -1;
#if defined(__arm__)
 __asm__ volatile("dsb sy":::"memory");*(volatile uint32_t *)(uintptr_t)(COMPACT_BASE+off)=v;__asm__ volatile("dsb sy":::"memory");return 0;
#else
 (void)off;(void)v;return -1;
#endif
}
cr_q20_compact_cfg_ops cr_q20_a9_compact_cfg_ops(cr_q20_a9_noncache *p){cr_q20_compact_cfg_ops o={p,read32,write32};return o;}
