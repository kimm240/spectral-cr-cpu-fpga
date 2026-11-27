// Exact-Q20 single/two-core Cortex-A9 benchmark on a shared integer grid.
// Board build assumes cached startup, SCU/L2 init and staged 4096x220 fixture.
// QEMU build validates function only; its timestamps are deliberately fake.
#include <stdint.h>
#include "cr_q20_cpu.h"
#include "cr_q20_mask55.h"
#define N 4096u
#define B 55u
#define MODES 10u
#define REPS 3u
#ifdef CR_QEMU_FUNCTIONAL
#define BASE 0x60000000u
#else
#define BASE 0u
#endif
#define GRID ((const uint32_t*)(BASE+0x01000000u))
#define PIXELS ((const uint16_t*)(BASE+0x01100000u))
#define OUTPUT ((uint32_t*)(BASE+0x02000000u))
#define STATUS ((uint8_t*)(BASE+0x02500000u))
#define COLD_TIMER ((volatile uint32_t*)(BASE+0x024c0000u))
#define EXPECTED ((const uint32_t*)(BASE+0x03000000u))
#define MASK ((const uint8_t*)(BASE+0x01400000u))
#define INDICES ((uint32_t*)(BASE+0x01500000u))
struct row {uint32_t mode,repeat,cycles,count0,count1,bad_values,bad_status;};
struct shared {volatile uint32_t magic,version,timer_kind,ready,epoch,done,mode,next,chunk,flags[2],turn,counts[2],failure,sctlr[2],rows;struct row result[MODES*REPS];};
_Static_assert(sizeof(struct row)==28 && sizeof(struct shared)==912,"result layout");
volatile struct shared g_q20_smp;
volatile uint32_t g_mask_selected;
static inline void dmb(void){__asm__ volatile("dmb sy":::"memory");}
#ifndef CR_QEMU_FUNCTIONAL
static inline uint32_t cycles(void){uint32_t v;__asm__ volatile("isb\n mrc p15,0,%0,c9,c13,0":"=r"(v)::"memory");return v;}
static void setup_pmu(void){uint32_t v;__asm__ volatile("mrc p15,0,%0,c9,c12,0":"=r"(v));v=(v|7u)&~8u;__asm__ volatile("mcr p15,0,%0,c9,c12,0"::"r"(v));v=0x80000000u;__asm__ volatile("mcr p15,0,%0,c9,c12,1\n isb"::"r"(v):"memory");}
#else
static uint32_t fake;static inline uint32_t cycles(void){return ++fake;}static void setup_pmu(void){}
static uint32_t sh(uint32_t op,void *arg){register uint32_t r0 __asm__("r0")=op;register void *r1 __asm__("r1")=arg;__asm__ volatile("svc 0x123456":"+r"(r0),"+r"(r1)::"memory");return r0;}
static void die(uint32_t c){uint32_t p[2]={0x20026,c};sh(0x20,p);for(;;){}}
#endif
static void lock(unsigned id){unsigned other=1-id;g_q20_smp.flags[id]=1;dmb();g_q20_smp.turn=other;dmb();while(g_q20_smp.flags[other]&&g_q20_smp.turn==other){}dmb();}
static void unlock(unsigned id){dmb();g_q20_smp.flags[id]=0;dmb();}
static void one(uint32_t index,unsigned fp){uint32_t p=INDICES[index];const uint16_t *in=PIXELS+p*B;uint32_t *out=OUTPUT+p*B;STATUS[p]=(uint8_t)(fp?cr_q20_cpu_valid_grid_fp(GRID,in,out,B):cr_q20_cpu_valid_grid(GRID,in,out,B));}
static void work(unsigned id){uint32_t n=0,mode=g_q20_smp.mode%5,fp=g_q20_smp.mode/5,count=g_mask_selected;
 if(mode==0){if(id==0)for(uint32_t p=0;p<count;p++){one(p,fp);n++;}}
 else if(mode==1){uint32_t lo=(id*count)/2,hi=((id+1)*count)/2;for(uint32_t p=lo;p<hi;p++){one(p,fp);n++;}}
 else if(mode==2){for(uint32_t p=id;p<count;p+=2){one(p,fp);n++;}}
 else for(;;){lock(id);uint32_t lo=g_q20_smp.next;g_q20_smp.next=lo+g_q20_smp.chunk;unlock(id);if(lo>=count)break;uint32_t hi=lo+g_q20_smp.chunk;if(hi>count)hi=count;for(uint32_t p=lo;p<hi;p++){one(p,fp);n++;}}
 g_q20_smp.counts[id]=n;dmb();
}
int main(void){
 uint32_t id,v;__asm__ volatile("mrc p15,0,%0,c0,c0,5":"=r"(id));id&=3;__asm__ volatile("mrc p15,0,%0,c1,c0,0":"=r"(v));g_q20_smp.sctlr[id]=v;setup_pmu();
 if(id==1){g_q20_smp.ready=1;dmb();uint32_t epoch=0;for(;;){while(g_q20_smp.epoch==epoch){}epoch=g_q20_smp.epoch;dmb();work(1);__asm__ volatile("dsb sy":::"memory");g_q20_smp.done=epoch;dmb();}}
 while(!g_q20_smp.ready){}dmb();g_q20_smp.magic=0;g_q20_smp.version=1;g_q20_smp.rows=0;g_q20_smp.failure=0;
#ifdef CR_QEMU_FUNCTIONAL
 g_q20_smp.timer_kind=0x46414b45u;
#else
 g_q20_smp.timer_kind=0x504d5531u;
#endif
 // First warmup runs the designated dynamic-16 mode for cold-image timing.
 uint32_t cold_start=cycles();
 if(cr_q20_validate_grid(GRID,B))g_q20_smp.failure++;
 for(unsigned rep=0;rep<=REPS;rep++)for(unsigned order=0;order<1;order++){
  unsigned mode=8;
  unsigned sched=mode%5;g_q20_smp.mode=mode;g_q20_smp.chunk=sched==3?16:64;g_q20_smp.next=0;g_q20_smp.flags[0]=g_q20_smp.flags[1]=0;g_q20_smp.counts[0]=g_q20_smp.counts[1]=0;
  dmb();uint32_t t=cycles();
  for(uint32_t p=0;p<N;p++)STATUS[p]=0xff;
  size_t selected=0;if(cr_q20_mask55_select(MASK,N,INDICES,N,&selected)){g_q20_smp.failure++;break;}g_mask_selected=(uint32_t)selected;
  for(uint32_t i=0;i<N*B;i++)OUTPUT[i]=0xffffffffu;
  if(sched){g_q20_smp.epoch++;dmb();}work(0);if(sched)while(g_q20_smp.done!=g_q20_smp.epoch){}__asm__ volatile("dsb sy":::"memory");uint32_t elapsed=cycles()-t;
  if(rep==0 && order==0) COLD_TIMER[0]=cycles()-cold_start;
  uint32_t bad=0,bad_status=0;for(uint32_t p=0;p<N;p++){unsigned flag=0;for(unsigned i=0;i<B;i++)flag|=MASK[p*B+i];if(STATUS[p]!=(flag?0xff:0))bad_status++;for(unsigned i=0;i<B;i++)if(OUTPUT[p*B+i]!=(flag?0xffffffffu:EXPECTED[p*B+i]))bad++;}
  if(rep){unsigned k=(rep-1)*MODES+mode;g_q20_smp.result[k].mode=mode;g_q20_smp.result[k].repeat=rep-1;g_q20_smp.result[k].cycles=elapsed;g_q20_smp.result[k].count0=g_q20_smp.counts[0];g_q20_smp.result[k].count1=g_q20_smp.counts[1];g_q20_smp.result[k].bad_values=bad;g_q20_smp.result[k].bad_status=bad_status;g_q20_smp.rows=k+1;}
  if(bad||bad_status||g_q20_smp.counts[0]+g_q20_smp.counts[1]!=g_mask_selected)g_q20_smp.failure++;
 }
 dmb();g_q20_smp.magic=0x51325331u;dmb();
#ifdef CR_QEMU_FUNCTIONAL
 if(g_q20_smp.failure)die(1);
 char name[]="q20_smp_results.bin";uint32_t a[3]={(uint32_t)(uintptr_t)name,5,sizeof(name)-1},h=sh(1,a);if(h==0xffffffffu)die(2);uint32_t w[3]={h,(uint32_t)(uintptr_t)&g_q20_smp,sizeof(g_q20_smp)};if(sh(5,w))die(3);uint32_t c[1]={h};if(sh(2,c))die(4);char msg[]="Q20_SMP_FUNCTION_PASS\n";sh(4,msg);die(0);
#endif
 for(;;)__asm__ volatile("wfi");
}
