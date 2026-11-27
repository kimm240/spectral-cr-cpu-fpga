#ifndef CR_Q20_BATCH_PACK_H
#define CR_Q20_BATCH_PACK_H
#include <stddef.h>
#include <stdint.h>
enum cr_q20_input_order { CR_Q20_PIXEL_MAJOR=0, CR_Q20_BAND_INTERLEAVED=1 };
/* Bounds cover up to one sample word per output and one status per frame. */
size_t cr_q20_input_words(unsigned frames,unsigned bands);
size_t cr_q20_output_capacity_words(unsigned frames,unsigned bands);
/* pixels are frame-major: frames*bands uint16 values. lanes must be distinct
 * and less than target_lanes (1..8).
 * Output must not overlap any input. Validation is complete before output is
 * modified. Return 0 on success. */
int cr_q20_pack_batch(unsigned target_lanes,unsigned frames,unsigned bands,const uint32_t *x,const uint16_t *pixels,const uint8_t *lanes,enum cr_q20_input_order order,uint64_t *out,size_t out_words);
#endif
