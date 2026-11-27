#ifndef CR_Q20_MASK55_FUSED_COMPACT_H
#define CR_Q20_MASK55_FUSED_COMPACT_H
#include <stddef.h>
#include <stdint.h>
/* Non-overlapping buffers; repeat first valid spectrum for missing lanes.
 * All indices and samples are checked before writing any output. */
static inline int cr_q20_mask55_fused_compact(const uint16_t *pixels,size_t count,
 const uint32_t *indices,size_t lanes,uint64_t *out,size_t capacity) {
 if(!pixels||!indices||!out||!lanes||lanes>4||capacity<55||count>SIZE_MAX/(55u*sizeof(uint32_t)))return -1;
 unsigned bad=0;
 for(size_t l=0;l<lanes;l++){
  if(indices[l]>=count||(l&&indices[l]<=indices[l-1]))return -1;
  const uint16_t *src=pixels+(size_t)indices[l]*55u;
  for(unsigned i=0;i<55;i++)bad|=src[i];
 }
 if(bad>=16384u)return -1;
 for(unsigned i=0;i<55;i++){
  uint64_t w=0;
  for(unsigned l=0;l<4;l++){
   uint16_t v=pixels[(size_t)indices[l<lanes?l:0]*55u+i];
   w|=((uint64_t)((l<<14)|v))<<(16*l);
  }
  out[i]=w;
 }
 return 0;
}
#endif
