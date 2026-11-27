#ifndef CR_Q20_MASK55_FUSED_COMPACT_DIRECT_H
#define CR_Q20_MASK55_FUSED_COMPACT_DIRECT_H
#include <stddef.h>
#include <stdint.h>
/* Fixed four-lane 55-band compact format. Non-overlapping buffers required.
 * Validate before writing; missing lanes repeat lane zero. */
static inline int cr_q20_mask55_fused_compact_direct(const uint16_t *pixels,size_t count,
 const uint32_t *indices,size_t lanes,uint64_t *out,size_t capacity){
 if(!pixels||!indices||!out||!lanes||lanes>4||capacity<55||count>SIZE_MAX/(55u*sizeof(uint32_t)))return -1;
 const uint16_t *src[4];unsigned bad=0;
 for(size_t l=0;l<lanes;l++){
  if(indices[l]>=count||(l&&indices[l]<=indices[l-1]))return -1;
  src[l]=pixels+(size_t)indices[l]*55u;
  for(unsigned i=0;i<55;i++)bad|=src[l][i];
 }
 if(bad>=16384u)return -1;
 for(size_t l=lanes;l<4;l++)src[l]=src[0];
 for(unsigned i=0;i<55;i++)
  out[i]=(uint64_t)src[0][i]|((uint64_t)(src[1][i]|0x4000u)<<16)|((uint64_t)(src[2][i]|0x8000u)<<32)|((uint64_t)(src[3][i]|0xc000u)<<48);
 return 0;
}
#endif
