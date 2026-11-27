#ifndef CR_Q20_SCATTER_DECODED55_H
#define CR_Q20_SCATTER_DECODED55_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "cr_q20_packed_decode.h"
/* Private pipeline helper: decoder, indices and image must not overlap and
 * must remain unchanged during validation and emission. Validate all four
 * lanes, including padding, and all destinations before writing any output. */
static inline int cr_q20_scatter_decoded55(const cr_packed_decoder *d,
 const uint32_t *indices, size_t lanes, uint32_t *image, size_t count) {
 const uint32_t *q[4];
 if(!d || d->lanes!=4 || d->bands!=55 || lanes>4 || count>SIZE_MAX/(55u*sizeof(uint32_t)) || (lanes && (!indices || !image)))return -1;
 for(unsigned l=0;l<4;l++){q[l]=cr_packed_result(d,l);if(!q[l])return -1;}
 for(size_t l=0;l<lanes;l++)if(indices[l]>=count || (l && indices[l]<=indices[l-1]))return -1;
 for(size_t l=0;l<lanes;l++)memcpy(image+(size_t)indices[l]*55u,q[l],55u*sizeof(*image));
 return 0;
}
#endif
