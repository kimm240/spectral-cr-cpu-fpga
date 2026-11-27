#include "cr_q20_pack55.h"
#include <stddef.h>
int cr_q20_grid55_prepare(cr_q20_grid55 *g,const uint32_t *x){
 if(!g||!x)return -1;
 for(unsigned i=0;i<55;i++)if(x[i]>=(1u<<27)||(i&&x[i]<=x[i-1]))return -1;
 for(unsigned i=0;i<55;i++)g->x[i]=x[i];
 return 0;
}
int cr_q20_pack55(const cr_q20_grid55 *g,const uint16_t *pixels,uint64_t *out){
 if(!g||!pixels||!out)return -1;
 unsigned bad=0;
 for(unsigned i=0;i<4u*55u;i++)bad|=pixels[i];
 if(bad>=1u<<14)return -1;
 for(unsigned l=0;l<4;l++)for(unsigned i=0;i<55;i++){
  unsigned k=l*55u+i;
  out[k]=((uint64_t)l<<48)|((uint64_t)pixels[k]<<32)|g->x[i];
 }
 return 0;
}
