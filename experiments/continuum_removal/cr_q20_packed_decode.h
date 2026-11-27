#ifndef CR_Q20_PACKED_DECODE_H
#define CR_Q20_PACKED_DECODE_H
#include <stdint.h>
#define CR_PACKED_MAX_LANES 8
#define CR_PACKED_MAX_BANDS 256
/* A decoder instance represents one batch, with at most one frame per lane.
 * Output data is provisional until the lane's completion status is accepted. */
typedef struct {
 unsigned lanes, bands;
 uint16_t count[CR_PACKED_MAX_LANES];
 uint8_t last[CR_PACKED_MAX_LANES], finished[CR_PACKED_MAX_LANES], status[CR_PACKED_MAX_LANES];
 uint32_t samples[CR_PACKED_MAX_LANES][CR_PACKED_MAX_BANDS];
} cr_packed_decoder;
int cr_packed_init(cr_packed_decoder *d, unsigned lanes, unsigned bands);
int cr_packed_feed(cr_packed_decoder *d, uint64_t word);
int cr_packed_finish(cr_packed_decoder *d, unsigned lane, unsigned status);
/* Decode one ordered-stream record, including status records with bit 63 set. */
int cr_packed_event(cr_packed_decoder *d, uint64_t word);
/* NULL until finished successfully; failed frames are never returned. */
const uint32_t *cr_packed_result(const cr_packed_decoder *d, unsigned lane);
#endif
