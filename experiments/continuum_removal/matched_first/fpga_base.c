/* Experimental two-core CPU/FPGA overlap. See Q20_PIPELINED_SOFTWARE.md.
 * No retry: any DMA or validation failure invalidates the whole image. */
#include <stdint.h>
#include <string.h>
#include <stdatomic.h>
#include "cr_q20_slot_queue4.h"
#include "cr_q20_fast_event_cross55.h"
#include "cr_q20_scatter_decoded55.h"
#include "cr_q20_compact55_split.h"
#include "cr_q20_compact55_dma_plan.h"
#include "cr_q20_a9_compact_cfg.h"
#include "cr_q20_init_metadata.h"
#include "cr_q20_batch_pack.h"
#include "cr_q20_pack55.h"
#include "cr_q20_mask55_fused_compact.h"
#include "cr_q20_a9_noncache.h"
#include "cr_q20_mask55.h"
#define N 4096u
#define B 55u
#define L 4u
#define MASK PTR(const uint8_t,0x01400000u)
#define INDICES PTR(uint32_t,0x01500000u)
#define REPS 3u
#define COLD_TIMER PTR(volatile uint32_t,0x024c0000u)
#ifdef CR_PIPE_MOCK
#define BASE UINT32_C(0x60000000)
#else
#define BASE UINT32_C(0)
#endif
#define PTR(type,addr) ((type *)(uintptr_t)(BASE+(addr)))
#define GRID PTR(const uint32_t,0x01000000u)
#define PIXELS PTR(const uint16_t,0x01100000u)
#define GOLD PTR(const uint32_t,0x03000000u)
#define INPUT(n) PTR(uint64_t,0x05000000u+((n)%2u)*0x2000u)
#define IMAGE PTR(uint32_t,0x02100000u)
#define DEC PTR(cr_packed_decoder,0x06010000u)
#define SCRATCH(n) PTR(uint64_t,0x06000000u+((n)%4u)*0x2000u)
#define OUTPUT(n) PTR(uint64_t,0x02000000u+((n)%4u)*0x2000u)
#define MAX_OUTPUT (L*(B+1u)*8u)
#define LIMIT 500000u
struct pipe_result {volatile uint32_t magic;_Atomic uint32_t error,initialized,done,worker_error;volatile uint32_t sctlr[2],runs;uint32_t cycles[REPS],bad[REPS];};
volatile struct pipe_result g_pipe_result;
cr_slot_queue g_pipe_queue;
volatile uint32_t g_mask_count,g_mask_batches;
#ifdef CR_PIPE_MOCK
extern int cr_pipe_mock_dma(unsigned n,const uint64_t *in,uint64_t *out,uint32_t *actual);
static uint32_t ticks(void){static uint32_t fake;return ++fake;}
static void pmu_init(void){}
static uint32_t sh(uint32_t op,void *arg){register uint32_t r0 __asm__("r0")=op;register void *r1 __asm__("r1")=arg;__asm__ volatile("svc 0x123456":"+r"(r0),"+r"(r1)::"memory");return r0;}
#else
static uint32_t ticks(void){uint32_t v;__asm__ volatile("isb\n mrc p15,0,%0,c9,c13,0":"=r"(v)::"memory");return v;}
static void pmu_init(void){uint32_t v;__asm__ volatile("mrc p15,0,%0,c9,c12,0":"=r"(v));v=(v|7u)&~8u;__asm__ volatile("mcr p15,0,%0,c9,c12,0"::"r"(v));v=0x80000000u;__asm__ volatile("mcr p15,0,%0,c9,c12,1\n isb"::"r"(v):"memory");}
#endif
static void barrier(void){__asm__ volatile("dmb sy":::"memory");}
static void finish(unsigned error){g_pipe_result.error=error;__asm__ volatile("dsb sy":::"memory");g_pipe_result.magic=0x51504950u;__asm__ volatile("dsb sy":::"memory");
#ifdef CR_PIPE_MOCK
 if(!error){char msg[]="Q20_PIPE_MOCK_PASS\n";sh(4,msg);}else{char msg[]="Q20_PIPE_MOCK_REJECTED\n";sh(4,msg);}uint32_t p[2]={0x20026,error};sh(0x20,p);
#endif
 for(;;)__asm__ volatile("wfi");}
int main(void){unsigned id,v;__asm__ volatile("mrc p15,0,%0,c0,c0,5":"=r"(id));id&=3;__asm__ volatile("mrc p15,0,%0,c1,c0,0":"=r"(v));g_pipe_result.sctlr[id]=v;
 if(id==1){barrier();while(!g_pipe_result.initialized){}barrier();
  uint32_t batches=g_mask_batches,count=g_mask_count;
  for(uint32_t seq=0;seq<(REPS+1u)*batches;seq++){
   cr_slot *s;while(!(s=cr_slot_consumer_acquire(&g_pipe_queue,seq))){if(g_pipe_result.error)for(;;)__asm__ volatile("wfi");}
   unsigned bad=s->batch!=seq||s->bytes>MAX_OUTPUT||(s->bytes&7u)||s->bytes<8u*L;
   if(!bad){size_t half=((s->bytes/8u)*5u/8u)*8u;memcpy((uint8_t *)SCRATCH(seq)+half,(const uint8_t *)OUTPUT(seq)+half,s->bytes-half);bad=cr_packed_init_metadata(DEC,L,B)!=0;
    for(uint32_t i=0;!bad&&i<s->bytes/8u;i++)if(cr_q20_fast_event_cross55(DEC,SCRATCH(seq)[i]))bad=1;
    unsigned offset=(seq%batches)*L,n=count-offset;if(n>L)n=L;
    if(!bad&&cr_q20_scatter_decoded55(DEC,INDICES+offset,n,IMAGE,N))bad=1;}
   if(bad){g_pipe_result.worker_error=1;barrier();}cr_slot_consumer_release(s);if(bad)for(;;)__asm__ volatile("wfi");
   if((seq%batches)==batches-1){__asm__ volatile("dsb sy":::"memory");g_pipe_result.done=seq/batches+1;barrier();}
  }for(;;)__asm__ volatile("wfi");
 }
 cr_q20_dma_plan plan[4];
#ifndef CR_PIPE_MOCK
 cr_q20_a9_noncache platform[4];cr_q20_dma_ops ops[4];
#endif
 while(!g_pipe_result.sctlr[1]){}barrier();pmu_init();uint32_t cold_start=ticks();
 for(unsigned i=0;i<4;i++){
  if(cr_q20_make_compact55_dma_plan((uint32_t)(uintptr_t)INPUT(i),B*8u,(uint32_t)(uintptr_t)OUTPUT(i),MAX_OUTPUT,14,8,&plan[i]))finish(1);
#ifndef CR_PIPE_MOCK
  if(cr_q20_a9_noncache_init(&platform[i],&plan[i]))finish(2);
  ops[i]=cr_q20_a9_noncache_ops(&platform[i]);
#endif
 }
 cr_q20_grid55 prepared_grid;if(cr_q20_grid55_prepare(&prepared_grid,GRID))finish(4);
#ifndef CR_PIPE_MOCK
 cr_q20_compact_cfg_ops cfg=cr_q20_a9_compact_cfg_ops(&platform[0]);
 if(cr_q20_compact55_load_grid(&cfg,GRID,B))finish(4);
#endif
 size_t initial=0;if(cr_q20_mask55_select(MASK,N,INDICES,N,&initial))finish(7);
 /* An all-excluded image has no DMA work. Do not release the consumer, and
    explicitly initialize every output to the excluded-pixel sentinel. */
 if(!initial){
  for(uint32_t rep=0;rep<=REPS;rep++){
   uint32_t start=ticks();size_t selected=0;
   if(rep && (cr_q20_mask55_select(MASK,N,INDICES,N,&selected)||selected))finish(7);
   for(uint32_t i=0;i<N*B;i++)IMAGE[i]=UINT32_MAX;
   barrier();uint32_t elapsed=ticks()-start,bad=0;
   if(!rep)COLD_TIMER[0]=ticks()-cold_start;
   for(uint32_t i=0;i<N*B;i++)if(IMAGE[i]!=UINT32_MAX)bad++;
   if(bad)finish(6);
   if(rep){g_pipe_result.cycles[rep-1]=elapsed;g_pipe_result.bad[rep-1]=bad;g_pipe_result.runs=rep;}
  }
  finish(0);
 }
 uint32_t batches=(uint32_t)((initial+L-1)/L);g_mask_count=(uint32_t)initial;g_mask_batches=batches;
 cr_slot_init(&g_pipe_queue);barrier();g_pipe_result.initialized=1;barrier();
 for(uint32_t rep=0;rep<=REPS;rep++){
  uint32_t start=ticks();
  /* The first frame uses the already validated preflight selection. MASK is
     required to remain immutable between preflight and processing. */
  size_t selected=initial;
  if(rep && (cr_q20_mask55_select(MASK,N,INDICES,N,&selected)||selected!=initial))finish(7);
  /* Selected pixels are completely overwritten by the consumer. Only clear
     excluded runs; the ordered index list is generated by mask55_select. */
  uint32_t begin=0;
  for(size_t k=0;k<selected;k++){
   uint32_t end=INDICES[k];
   if(end>begin)memset(IMAGE+(size_t)begin*B,0xff,(size_t)(end-begin)*B*sizeof(*IMAGE));
   begin=end+1;
  }
  if(begin<N)memset(IMAGE+(size_t)begin*B,0xff,(size_t)(N-begin)*B*sizeof(*IMAGE));
  uint32_t first_seq=rep*batches;unsigned first_n=(unsigned)selected;if(first_n>L)first_n=L;
  if(cr_q20_mask55_fused_compact(PIXELS,N,INDICES,first_n,INPUT(first_seq),B))finish(4);
  for(uint32_t b=0;b<batches;b++){
   uint32_t seq=rep*batches+b;cr_slot *s;while(!(s=cr_slot_producer_acquire(&g_pipe_queue,seq))){if(g_pipe_result.worker_error)finish(3);}
   uint32_t actual=0;
#ifndef CR_PIPE_MOCK
   cr_q20_compact55_split txn={0};
   if(cr_q20_compact55_start(&txn,&ops[seq%4],&cfg,&plan[seq%4],INPUT(seq),OUTPUT(seq),LIMIT))finish(5);
#endif
   if(b+1u<batches){
    unsigned next_offset=(b+1u)*L,next_n=(unsigned)selected-next_offset;if(next_n>L)next_n=L;
    if(cr_q20_mask55_fused_compact(PIXELS,N,INDICES+next_offset,next_n,INPUT(seq+1u),B)){
#ifndef CR_PIPE_MOCK
     if(cr_q20_compact55_finish(&txn,&actual))finish(5);
#endif
     finish(4);
    }
   }
#ifdef CR_PIPE_MOCK
   if(cr_pipe_mock_dma(b,INPUT(seq),OUTPUT(seq),&actual))finish(5);
#else
   if(cr_q20_compact55_finish(&txn,&actual))finish(5);
#endif
   if(actual>MAX_OUTPUT || (actual&7u) || actual<8u*L)finish(5);
   memcpy(SCRATCH(seq),OUTPUT(seq),((actual/8u)*5u/8u)*8u);
   s->batch=seq;s->bytes=actual;cr_slot_producer_publish(s);
  }
  while(g_pipe_result.done!=rep+1){if(g_pipe_result.worker_error)finish(3);}__asm__ volatile("dsb sy":::"memory");uint32_t elapsed=ticks()-start;
  if(!rep)COLD_TIMER[0]=ticks()-cold_start;
  uint32_t bad=0;for(uint32_t p=0;p<N;p++){unsigned flag=0;for(unsigned i=0;i<B;i++)flag|=MASK[p*B+i];for(unsigned i=0;i<B;i++)if(IMAGE[p*B+i]!=(flag?UINT32_MAX:GOLD[p*B+i]))bad++;}
  if(bad)finish(6);
  if(rep){g_pipe_result.cycles[rep-1]=elapsed;g_pipe_result.bad[rep-1]=bad;g_pipe_result.runs=rep;}
 }
 finish(0);return 0;
}
