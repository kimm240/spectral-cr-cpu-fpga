#ifndef CR_Q20_DMA_TRANSACTION_H
#define CR_Q20_DMA_TRANSACTION_H
#include <stddef.h>
#include <stdint.h>
#include "cr_q20_dma_plan.h"
enum cr_q20_device {CR_Q20_DMA=0,CR_Q20_ACCEL=1};
enum cr_q20_sync {CR_Q20_SYNC_INPUT_DEVICE=0,CR_Q20_SYNC_OUTPUT_DEVICE=1,CR_Q20_SYNC_OUTPUT_CPU=2};
/* All MMIO callbacks must preserve ordering, report bus errors, and refer to
 * the verified direct-register AXI DMA and matching RTL instance. Cache sync
 * callbacks operate on CPU virtual buffers; abort must reset/quiesce BOTH
 * engines. This is an experimental abstraction, not a hardware binding. */
typedef struct {
 void *ctx;
 int (*read32)(void *ctx,enum cr_q20_device dev,uint32_t offset,uint32_t *value);
 int (*write32)(void *ctx,enum cr_q20_device dev,uint32_t offset,uint32_t value);
 int (*sync)(void *ctx,enum cr_q20_sync op,void *cpu,size_t bytes);
 int (*barrier)(void *ctx);
 int (*abort)(void *ctx);
} cr_q20_dma_ops;
enum cr_q20_run_result {CR_Q20_RUN_OK=0,CR_Q20_RUN_INVALID=-1,CR_Q20_RUN_IO=-2,CR_Q20_RUN_BUSY=-3,CR_Q20_RUN_DMA_ERROR=-4,CR_Q20_RUN_ACCEL_ERROR=-5,CR_Q20_RUN_TIMEOUT=-6,CR_Q20_RUN_LENGTH=-7,CR_Q20_RUN_ABORT_FAILED=-8};
/* Exclusive access to both engines is required. Buffers, plan, ops and
 * actual_bytes must not overlap. actual_bytes is zero on every failure; the
 * caller must discard output. On any failure after MMIO writes, abort is
 * invoked; a successful abort still needs platform-specific review. Success
 * only establishes transport completion; decode/validate every event. */
int cr_q20_run_dma_batch(const cr_q20_dma_ops *ops,const cr_q20_dma_plan *plan,unsigned target_lanes,const uint8_t *lanes,
 void *input_cpu,void *output_cpu,unsigned poll_limit,uint32_t *actual_bytes);
#endif
