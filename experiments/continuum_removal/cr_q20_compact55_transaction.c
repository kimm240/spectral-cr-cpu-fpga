#include "cr_q20_compact55_transaction.h"
#include "cr_q20_compact55_dma_plan.h"
#define MM2S_CR 0x00u
#define MM2S_SR 0x04u
#define MM2S_SA 0x18u
#define MM2S_LEN 0x28u
#define S2MM_CR 0x30u
#define S2MM_SR 0x34u
#define S2MM_DA 0x48u
#define S2MM_LEN 0x58u
#define DMA_HALTED 1u
#define DMA_IDLE 2u
#define DMA_SG 8u
#define DMA_ERRORS 0x4770u
#define DMA_IRQ_CLEAR 0x7000u
#define DMA_IOC 0x1000u
static int rd(const cr_q20_dma_ops *o,enum cr_q20_device d,uint32_t off,uint32_t *v){return o->read32(o->ctx,d,off,v);}
static int wr(const cr_q20_dma_ops *o,enum cr_q20_device d,uint32_t off,uint32_t v){return o->write32(o->ctx,d,off,v);}
static int failed(const cr_q20_dma_ops *o,int code){return o->abort(o->ctx)?CR_Q20_RUN_ABORT_FAILED:code;}
int cr_q20_run_compact55_batch(const cr_q20_dma_ops *o,const cr_q20_compact_cfg_ops *cfg,const cr_q20_dma_plan *p,void *in,void *out,unsigned limit,uint32_t *actual){
 cr_q20_dma_plan q;uint32_t tx,rx,st,n,compact;int running;
 if(actual)*actual=0;
 if(!o||!cfg||!cfg->read32||!cfg->write32||!p||!in||!out||!actual||!limit||!o->read32||!o->write32||!o->sync||!o->barrier||!o->abort)return CR_Q20_RUN_INVALID;
 if(cr_q20_make_compact55_dma_plan(p->input_address,p->input_bytes,p->output_address,p->output_bytes,p->length_width,p->alignment,&q)||q.input_bytes!=p->input_bytes||q.output_bytes!=p->output_bytes||p->frames!=4||p->bands!=55||p->lane_mask!=15)return CR_Q20_RUN_INVALID;
 if(cfg->read32(cfg->ctx,0,&compact))return CR_Q20_RUN_IO;
 if((compact&15u)!=3u)return CR_Q20_RUN_BUSY;
 if(rd(o,CR_Q20_DMA,MM2S_SR,&tx)||rd(o,CR_Q20_DMA,S2MM_SR,&rx)||rd(o,CR_Q20_ACCEL,0,&st))return CR_Q20_RUN_IO;
 if((tx|rx)&(DMA_SG|DMA_ERRORS))return CR_Q20_RUN_DMA_ERROR;
 if(!(tx&(DMA_HALTED|DMA_IDLE))||!(rx&(DMA_HALTED|DMA_IDLE))||(st&7))return CR_Q20_RUN_BUSY;
 if(o->sync(o->ctx,CR_Q20_SYNC_INPUT_DEVICE,in,p->input_bytes)||o->sync(o->ctx,CR_Q20_SYNC_OUTPUT_DEVICE,out,p->output_bytes)||o->barrier(o->ctx))return CR_Q20_RUN_IO;
 if(wr(o,CR_Q20_DMA,MM2S_SR,DMA_IRQ_CLEAR)||wr(o,CR_Q20_DMA,S2MM_SR,DMA_IRQ_CLEAR))return failed(o,CR_Q20_RUN_IO);
 if(rd(o,CR_Q20_DMA,MM2S_SR,&tx)||rd(o,CR_Q20_DMA,S2MM_SR,&rx))return failed(o,CR_Q20_RUN_IO);
 if((tx|rx)&(DMA_SG|DMA_ERRORS|DMA_IOC))return failed(o,CR_Q20_RUN_DMA_ERROR);
 if(wr(o,CR_Q20_DMA,S2MM_CR,1)||wr(o,CR_Q20_DMA,MM2S_CR,1))return failed(o,CR_Q20_RUN_IO);
 running=0;for(unsigned i=0;i<limit;i++){
  if(rd(o,CR_Q20_DMA,MM2S_SR,&tx)||rd(o,CR_Q20_DMA,S2MM_SR,&rx))return failed(o,CR_Q20_RUN_IO);
  if((tx|rx)&DMA_ERRORS)return failed(o,CR_Q20_RUN_DMA_ERROR);
  if(!((tx|rx)&DMA_HALTED)){running=1;break;}
 }
 if(!running)return failed(o,CR_Q20_RUN_TIMEOUT);
 if(wr(o,CR_Q20_DMA,S2MM_DA,p->output_address)||wr(o,CR_Q20_DMA,S2MM_LEN,p->output_bytes)||
    wr(o,CR_Q20_ACCEL,0x04,p->frames)||wr(o,CR_Q20_ACCEL,0x08,p->bands)||wr(o,CR_Q20_ACCEL,0x0c,p->lane_mask)||wr(o,CR_Q20_ACCEL,0,1)||
    cfg->write32(cfg->ctx,12,1)||wr(o,CR_Q20_DMA,MM2S_SA,p->input_address)||wr(o,CR_Q20_DMA,MM2S_LEN,p->input_bytes))return failed(o,CR_Q20_RUN_IO);
 running=0;for(unsigned i=0;i<limit;i++){
  if(rd(o,CR_Q20_DMA,MM2S_SR,&tx)||rd(o,CR_Q20_DMA,S2MM_SR,&rx)||rd(o,CR_Q20_ACCEL,0,&st))return failed(o,CR_Q20_RUN_IO);
  if((tx|rx)&DMA_ERRORS)return failed(o,CR_Q20_RUN_DMA_ERROR);
  if(cfg->read32(cfg->ctx,0,&compact))return failed(o,CR_Q20_RUN_IO);
  if(compact&8u)return failed(o,CR_Q20_RUN_ACCEL_ERROR);
  if(st&2u)return failed(o,CR_Q20_RUN_ACCEL_ERROR);
  if((tx&DMA_IOC)&&(rx&DMA_IOC)&&!(st&5u)){running=1;break;}
 }
 if(!running)return failed(o,CR_Q20_RUN_TIMEOUT);
 if(cfg->read32(cfg->ctx,0,&compact))return failed(o,CR_Q20_RUN_IO);
 if((compact&15u)!=3u)return failed(o,CR_Q20_RUN_ACCEL_ERROR);
 if(rd(o,CR_Q20_DMA,S2MM_LEN,&n))return failed(o,CR_Q20_RUN_IO);
 if(n<8u*p->frames||n>p->output_bytes||(n&7u))return failed(o,CR_Q20_RUN_LENGTH);
 if(o->barrier(o->ctx)||o->sync(o->ctx,CR_Q20_SYNC_OUTPUT_CPU,out,p->output_bytes)||o->barrier(o->ctx))return failed(o,CR_Q20_RUN_IO);
 *actual=n;return CR_Q20_RUN_OK;
}

int cr_q20_compact55_load_grid(const cr_q20_compact_cfg_ops *c,const uint32_t *grid,unsigned count){
 uint32_t status;if(!c||!c->read32||!c->write32||!grid||count!=55)return CR_Q20_RUN_INVALID;
 for(unsigned i=0;i<count;i++)if(grid[i]>=(1u<<27)||(i&&grid[i]<=grid[i-1]))return CR_Q20_RUN_INVALID;
 if(c->read32(c->ctx,0,&status))return CR_Q20_RUN_IO;
 if(!(status&1u)||(status&12u))return CR_Q20_RUN_BUSY;
 for(unsigned i=0;i<count;i++)if(c->write32(c->ctx,4,i)||c->write32(c->ctx,8,grid[i]))return CR_Q20_RUN_IO;
 if(c->read32(c->ctx,0,&status))return CR_Q20_RUN_IO;
 return (status&15u)==3u?CR_Q20_RUN_OK:CR_Q20_RUN_ACCEL_ERROR;
}
