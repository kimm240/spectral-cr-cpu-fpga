#ifndef CR_Q20_INIT_METADATA_H
#define CR_Q20_INIT_METADATA_H
#include <stddef.h>
#include <string.h>
#include "cr_q20_packed_decode.h"
/* The sample array remains provisional until each lane has exactly B samples
 * and a successful status. Every exposed element must have been overwritten. */
static inline int cr_packed_init_metadata(cr_packed_decoder *d, unsigned lanes, unsigned bands) {
 if (!d || !lanes || lanes > CR_PACKED_MAX_LANES || bands < 2 || bands > CR_PACKED_MAX_BANDS) return -1;
 memset(d, 0, offsetof(cr_packed_decoder, samples));
 d->lanes = lanes; d->bands = bands;
 return 0;
}
#endif
