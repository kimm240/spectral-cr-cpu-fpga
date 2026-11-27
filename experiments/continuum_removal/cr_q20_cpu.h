#ifndef CR_Q20_CPU_H
#define CR_Q20_CPU_H
#include <stdint.h>
/* Contract matches narrow RTL: x<2^27, y<2^14, increasing grid,
 * 2..256 bands, floor Q1.20 with saturation. 1=invalid, 2=zero
 * continuum; any nonzero status invalidates the whole output frame. */
int cr_q20_validate_grid(const uint32_t *x,unsigned n);
/* Caller must have validated the identical unmodified grid for this batch. */
int cr_q20_cpu_valid_grid(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n);
/* Same integer-exact output, with FP64 ratio estimate and integer correction. */
int cr_q20_cpu_valid_grid_fp(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n);
/* Requires 0 <= numerator < denominator < 2^41. */
uint32_t cr_q20_ratio_fp(uint64_t numerator,uint64_t denominator);
int cr_q20_cpu(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n);
#endif
