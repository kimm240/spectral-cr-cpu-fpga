#ifndef CR_Q20_FAST_EVENT_CROSS55_H
#define CR_Q20_FAST_EVENT_CROSS55_H
#include "cr_q20_fast_event55.h"
/* Requires decoder initialized and kept at exactly 4 lanes, 55 bands.
 * Invalid and other event kinds are delegated to the existing validator. */
static inline int cr_q20_fast_event_cross55(cr_packed_decoder *d, uint64_t w) {
 unsigned l0=(unsigned)((w>>21)&7u), l1=(unsigned)((w>>46)&7u);
 if ((w>>51)==0 && ((w>>50)&1u) && l0!=l1 && l0<4u && l1<4u) {
  unsigned q0=(unsigned)(w&0x1fffffu), q1=(unsigned)((w>>25)&0x1fffffu);
  unsigned last0=(unsigned)((w>>24)&1u), last1=(unsigned)((w>>49)&1u);
  unsigned n0=d->count[l0], n1=d->count[l1];
  if (q0<=0x100000u && q1<=0x100000u && !d->finished[l0] && !d->finished[l1] &&
      !d->last[l0] && !d->last[l1] && n0<55u && n1<55u &&
      last0==(n0==54u) && last1==(n1==54u)) {
   d->samples[l0][n0]=q0; d->samples[l1][n1]=q1;
   d->count[l0]=(uint16_t)(n0+1u); d->count[l1]=(uint16_t)(n1+1u);
   d->last[l0]=(uint8_t)last0; d->last[l1]=(uint8_t)last1;
   return 0;
  }
 }
 return cr_q20_fast_event55(d,w);
}
#endif
