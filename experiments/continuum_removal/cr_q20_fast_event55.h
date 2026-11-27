#ifndef CR_Q20_FAST_EVENT55_H
#define CR_Q20_FAST_EVENT55_H
#include "cr_q20_packed_decode.h"
/* Caller must keep decoder initialized to 4 lanes and 55 bands.
 * Fast path is observationally equivalent to cr_packed_event for a validated
 * same-lane pair. Every other word uses the original full validator. */
static inline int cr_q20_fast_event55(cr_packed_decoder *d, uint64_t w) {
 unsigned lane=(unsigned)((w>>21)&7u), lane1=(unsigned)((w>>46)&7u);
 unsigned q0=(unsigned)(w&0x1fffffu), q1=(unsigned)((w>>25)&0x1fffffu);
 if ((w>>51)==0 && ((w>>50)&1u) && lane==lane1 && lane<4u &&
     q0<=0x100000u && q1<=0x100000u && !d->finished[lane] && !d->last[lane] &&
     !((w>>24)&1u)) {
  unsigned count=d->count[lane];
  if(count+1u<55u && ((w>>49)&1u)==(count+2u==55u)) {
   d->samples[lane][count]=q0;d->samples[lane][count+1]=q1;
   d->count[lane]=(uint16_t)(count+2u);d->last[lane]=(uint8_t)((w>>49)&1u);return 0;
  }
 }
 return cr_packed_event(d,w);
}
#endif
