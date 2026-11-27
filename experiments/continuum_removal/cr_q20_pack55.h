#ifndef CR_Q20_PACK55_H
#define CR_Q20_PACK55_H
#include <stdint.h>
/* A prepared grid is private to one execution and must not be mutated. */
typedef struct { uint32_t x[55]; } cr_q20_grid55;
int cr_q20_grid55_prepare(cr_q20_grid55 *g,const uint32_t *x);
/* Four pixel-major spectra; output must not overlap grid or pixels.
 * Invalid samples reject without changing any output word. */
int cr_q20_pack55(const cr_q20_grid55 *g,const uint16_t *pixels,uint64_t *out);
#endif
