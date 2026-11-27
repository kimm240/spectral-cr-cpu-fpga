#include "cr_q20_cpu.h"
int cr_q20_validate_grid(const uint32_t *x,unsigned n){
 if(!x||n<2||n>256)return 1;
 for(unsigned i=0;i<n;i++)if(x[i]>=(1u<<27)||(i&&x[i]<=x[i-1]))return 1;
 return 0;
}
uint32_t cr_q20_ratio_fp(uint64_t num,uint64_t den){
 uint64_t target=num<<20;double guess=((double)num/(double)den)*1048576.0;
 uint32_t q=(uint32_t)guess;if(q>(1u<<20))q=1u<<20;
 while(q && (uint64_t)q*den>target)--q;
 while(q<(1u<<20) && (uint64_t)(q+1u)*den<=target)++q;
 return q;
}
static __attribute__((always_inline)) inline int q20_impl(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n,int fp){
 if(!x||!y||!out||n<2||n>256)return 1;
 for(unsigned i=0;i<n;i++)if(y[i]>=(1u<<14))return 1;
 uint16_t stack[256];unsigned count=0;
 for(unsigned i=0;i<n;i++){
  while(count>=2){unsigned a=stack[count-2],b=stack[count-1];
   int64_t da=(int64_t)x[b]-x[a],db=(int64_t)x[i]-x[b];
   int64_t ya=(int64_t)y[i]-y[b],yb=(int64_t)y[b]-y[a];
   if(da*ya-yb*db<0)break;
   --count;
  }
  stack[count++]=(uint16_t)i;
 }
 for(unsigned k=0;k+1<count;k++){
  unsigned a=stack[k],b=stack[k+1];uint64_t span=(uint64_t)x[b]-x[a];
  if(!y[a])return 2;
  out[a]=1u<<20;
  for(unsigned i=a+1;i<b;i++){
   uint64_t den=(uint64_t)y[a]*(x[b]-x[i])+(uint64_t)y[b]*(x[i]-x[a]);
   if(!den)return 2;
   uint64_t num=(uint64_t)y[i]*span;out[i]=num>=den?(1u<<20):(fp?cr_q20_ratio_fp(num,den):(uint32_t)((num<<20)/den));
  }
 }
 if(!y[n-1])return 2;
 out[n-1]=1u<<20;return 0;
}
int cr_q20_cpu_valid_grid(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n){return q20_impl(x,y,out,n,0);}
int cr_q20_cpu_valid_grid_fp(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n){return q20_impl(x,y,out,n,1);}
int cr_q20_cpu(const uint32_t *x,const uint16_t *y,uint32_t *out,unsigned n){
 int s=cr_q20_validate_grid(x,n);return s?s:cr_q20_cpu_valid_grid(x,y,out,n);
}
