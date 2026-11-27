#ifndef CR_Q20_SLOT_QUEUE4_H
#define CR_Q20_SLOT_QUEUE4_H
#include <stdatomic.h>
#include <stdint.h>
/* SPSC queue: producer acquires, fills and publishes slot n before n+1;
 * consumer reads/releases in that same order. Payload ownership transfers on
 * publish/release; each worker alone owns its own sequence counter. DMA cache
 * ownership and quiescence are the caller's responsibility. Never reset a
 * live queue; stop both workers and quiesce hardware first. */
#define CR_SLOT_COUNT 4u
typedef struct { _Atomic unsigned state; uint32_t batch; uint32_t bytes; } cr_slot;
typedef struct { cr_slot slot[CR_SLOT_COUNT]; } cr_slot_queue;
void cr_slot_init(cr_slot_queue *q);
cr_slot *cr_slot_producer_acquire(cr_slot_queue *q, uint32_t sequence);
void cr_slot_producer_publish(cr_slot *s);
cr_slot *cr_slot_consumer_acquire(cr_slot_queue *q, uint32_t sequence);
void cr_slot_consumer_release(cr_slot *s);
#endif
