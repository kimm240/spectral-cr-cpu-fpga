#include "cr_q20_slot_queue4.h"
void cr_slot_init(cr_slot_queue *q){for(unsigned i=0;i<CR_SLOT_COUNT;i++){atomic_init(&q->slot[i].state,0);q->slot[i].batch=0;q->slot[i].bytes=0;}}
cr_slot *cr_slot_producer_acquire(cr_slot_queue *q,uint32_t n){cr_slot *s=&q->slot[n%CR_SLOT_COUNT];return atomic_load_explicit(&s->state,memory_order_acquire)==0?s:0;}
void cr_slot_producer_publish(cr_slot *s){atomic_store_explicit(&s->state,1,memory_order_release);}
cr_slot *cr_slot_consumer_acquire(cr_slot_queue *q,uint32_t n){cr_slot *s=&q->slot[n%CR_SLOT_COUNT];return atomic_load_explicit(&s->state,memory_order_acquire)==1?s:0;}
void cr_slot_consumer_release(cr_slot *s){atomic_store_explicit(&s->state,0,memory_order_release);}
