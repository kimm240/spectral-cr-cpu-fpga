#include "cr_q20_a9_noncache.h"
#include <stddef.h>

#define ACCEL_BASE UINT32_C(0x40000800)
#define DMA_BASE UINT32_C(0x40400000)
static int inside(uint32_t a,uint32_t n,uint32_t lo,uint32_t hi){return n&&a>=lo&&a<hi&&n<=hi-a;}
int cr_q20_a9_section_identity_noncache(uint32_t d,uint32_t va){
 /* ARMv7 short-descriptor section: TEX=001, C=B=0; identity PA, S=1. */
 return (d&3u)==2u&&!(d&(1u<<18))&&(d&UINT32_C(0xfff00000))==(va&UINT32_C(0xfff00000))&&
        (d&UINT32_C(0x0000700c))==UINT32_C(0x00001000)&&(d&(1u<<16))!=0;
}
#if defined(__arm__)
static int section_device(uint32_t d,uint32_t va){
 /* Strongly ordered or shareable device section, identity mapped. */
 uint32_t attr=d&UINT32_C(0x0000700c);
 return (d&3u)==2u&&!(d&(1u<<18))&&(d&UINT32_C(0xfff00000))==(va&UINT32_C(0xfff00000))&&
        (attr==0u||attr==4u);
}
static inline void sync_barrier(void){__asm__ volatile("dsb sy":::"memory");}
static int check_map(uint32_t a,uint32_t n,int device){
 uint32_t sctlr,ttbcr,ttbr0,cpsr;
 __asm__ volatile("mrs %0,cpsr":"=r"(cpsr));
 if((cpsr&31u)==16u)return 0;
 __asm__ volatile("mrc p15,0,%0,c1,c0,0":"=r"(sctlr));
 __asm__ volatile("mrc p15,0,%0,c2,c0,2":"=r"(ttbcr));
 __asm__ volatile("mrc p15,0,%0,c2,c0,0":"=r"(ttbr0));
 if(!(sctlr&1u)||(ttbcr&UINT32_C(0x80000017)))return 0;
 volatile const uint32_t *table=(volatile const uint32_t *)(uintptr_t)(ttbr0&UINT32_C(0xffffc000));
 uint32_t first=a>>20,last=(a+n-1u)>>20;
 for(uint32_t i=first;i<=last;i++){uint32_t d=table[i],va=i<<20;if(device?!section_device(d,va):!cr_q20_a9_section_identity_noncache(d,va))return 0;}
 return 1;
}
#else
static inline void sync_barrier(void){}
static int check_map(uint32_t a,uint32_t n,int device){(void)a;(void)n;(void)device;return 0;}
#endif
static int valid_reg(enum cr_q20_device d,uint32_t off){
 if(d==CR_Q20_ACCEL)return off==0||off==4||off==8||off==12;
 if(d==CR_Q20_DMA)return off==0||off==4||off==0x18||off==0x28||off==0x30||off==0x34||off==0x48||off==0x58;
 return 0;
}
static int mmio_read(void *p,enum cr_q20_device d,uint32_t off,uint32_t *v){cr_q20_a9_noncache *c=p;if(!c||c->poisoned||!v||!valid_reg(d,off))return -1;
 sync_barrier();*v=*(volatile uint32_t *)(uintptr_t)((d==CR_Q20_DMA?DMA_BASE:ACCEL_BASE)+off);sync_barrier();return 0;}
static int mmio_write(void *p,enum cr_q20_device d,uint32_t off,uint32_t v){cr_q20_a9_noncache *c=p;if(!c||c->poisoned||!valid_reg(d,off))return -1;
 sync_barrier();*(volatile uint32_t *)(uintptr_t)((d==CR_Q20_DMA?DMA_BASE:ACCEL_BASE)+off)=v;sync_barrier();return 0;}
static int sync_mem(void *p,enum cr_q20_sync op,void *ptr,size_t n){cr_q20_a9_noncache *c=p;if(!c||c->poisoned)return -1;
 uint32_t a=op==CR_Q20_SYNC_INPUT_DEVICE?c->input_addr:c->output_addr,s=op==CR_Q20_SYNC_INPUT_DEVICE?c->input_size:c->output_size;
 if((op!=CR_Q20_SYNC_INPUT_DEVICE&&op!=CR_Q20_SYNC_OUTPUT_DEVICE&&op!=CR_Q20_SYNC_OUTPUT_CPU)||(uintptr_t)ptr!=a||n!=s)return -1;
 sync_barrier();return 0;}
static int barrier(void *p){cr_q20_a9_noncache *c=p;if(!c||c->poisoned)return -1;sync_barrier();return 0;}
static int abort_unavailable(void *p){cr_q20_a9_noncache *c=p;if(c)c->poisoned=1;return -1;}
int cr_q20_a9_noncache_init(cr_q20_a9_noncache *c,const cr_q20_dma_plan *p){
 if(!c||!p)return -1;
 c->poisoned=1;
 if((p->input_address&31u)||(p->output_address&31u)||
    !inside(p->input_address,p->input_bytes,UINT32_C(0x05000000),UINT32_C(0x05500000))||
    !inside(p->output_address,p->output_bytes,UINT32_C(0x02000000),UINT32_C(0x02400000))||
    !check_map(p->input_address,p->input_bytes,0)||!check_map(p->output_address,p->output_bytes,0)||
    !check_map(ACCEL_BASE,4096,1)||!check_map(DMA_BASE,65536,1))return -1;
 c->input_addr=p->input_address;c->input_size=p->input_bytes;c->output_addr=p->output_address;c->output_size=p->output_bytes;c->poisoned=0;return 0;
}
cr_q20_dma_ops cr_q20_a9_noncache_ops(cr_q20_a9_noncache *ctx){cr_q20_dma_ops o={ctx,mmio_read,mmio_write,sync_mem,barrier,abort_unavailable};return o;}
