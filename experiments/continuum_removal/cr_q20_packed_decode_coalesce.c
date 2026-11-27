#include "cr_q20_packed_decode.h"
#include <string.h>

int cr_packed_init(cr_packed_decoder *d, unsigned lanes, unsigned bands) {
 if (!d || !lanes || lanes>CR_PACKED_MAX_LANES || bands<2 || bands>CR_PACKED_MAX_BANDS) return -1;
 memset(d,0,sizeof(*d)); d->lanes=lanes; d->bands=bands; return 0;
}
int cr_packed_feed(cr_packed_decoder *d, uint64_t word) {
 if (!d || !d->lanes || (word>>51)) return -1;
 unsigned two=(unsigned)((word>>50)&1), lane0=(unsigned)((word>>21)&7), lane1=(unsigned)((word>>46)&7);
 unsigned last0=(unsigned)((word>>24)&1),last1=(unsigned)((word>>49)&1);
 uint32_t q0=(uint32_t)(word&0x1fffff),q1=(uint32_t)((word>>25)&0x1fffff);
 if ((!two && ((word>>25)&0x1ffffff)) || lane0>=d->lanes || (two&&(lane1>=d->lanes)) || q0>0x100000 || (two&&q1>0x100000)) return -1;
 if (d->finished[lane0]||d->last[lane0]||d->count[lane0]>=d->bands||last0!=(d->count[lane0]==d->bands-1)) return -1;
 if (two) { unsigned prior=d->count[lane1]+(lane0==lane1); if(d->finished[lane1]||d->last[lane1]||(lane0==lane1&&last0)||prior>=d->bands||last1!=(prior==d->bands-1)) return -1; }
 d->samples[lane0][d->count[lane0]++]=q0;d->last[lane0]=(uint8_t)last0;
 if(two){d->samples[lane1][d->count[lane1]++]=q1;d->last[lane1]=(uint8_t)last1;}
 return 0;
}
int cr_packed_finish(cr_packed_decoder *d,unsigned lane,unsigned status) {
 if (!d || !d->lanes || lane>=d->lanes || status>3 || d->finished[lane]) return -1;
 if (!status&&(d->count[lane]!=d->bands||!d->last[lane])) return -1;
 d->status[lane]=(uint8_t)status;d->finished[lane]=1;return 0;
}
int cr_packed_event(cr_packed_decoder *d,uint64_t word) {
 if (!(word>>63)) return cr_packed_feed(d,word);
 if (word & UINT64_C(0x7fffffffffffffe0)) return -1;
 return cr_packed_finish(d,(unsigned)((word>>2)&7),(unsigned)(word&3));
}
const uint32_t *cr_packed_result(const cr_packed_decoder *d,unsigned lane) {
 return d&&d->lanes&&lane<d->lanes&&d->finished[lane]&&!d->status[lane]?d->samples[lane]:0;
}
