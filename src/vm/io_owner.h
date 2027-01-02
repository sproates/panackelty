#ifndef PANACKELTY_IO_OWNER_H
#define PANACKELTY_IO_OWNER_H
#include <stdatomic.h>
#include <stddef.h>
#include <stdlib.h>
/* Internal task-local ledger. A producer retains a reference from admission
 * through final payload/descriptor/temporary-resource cleanup. Counts are
 * bounded by the existing adapter admission limits, not by source integers. */
typedef struct VMIOOwner { atomic_size_t references, active; atomic_bool failed; } VMIOOwner;
static inline VMIOOwner *io_owner_create(void)
{
    VMIOOwner *owner=calloc(1,sizeof(*owner));
    if(owner) { atomic_init(&owner->references,1); atomic_init(&owner->active,0); atomic_init(&owner->failed,0); }
    return owner;
}
static inline void io_owner_release(VMIOOwner *owner)
{ if(owner && atomic_fetch_sub(&owner->references,1)==1) free(owner); }
static inline void io_owner_enter(VMIOOwner *owner)
{ if(owner) { atomic_fetch_add(&owner->references,1); atomic_fetch_add(&owner->active,1); } }
static inline void io_owner_leave(VMIOOwner *owner)
{ if(owner) { atomic_fetch_sub(&owner->active,1); io_owner_release(owner); } }
static inline size_t io_owner_active(const VMIOOwner *owner)
{ return owner?atomic_load(&owner->active):0; }
static inline void io_owner_fail(VMIOOwner *owner)
{ if(owner) atomic_store(&owner->failed,1); }
static inline int io_owner_failed(const VMIOOwner *owner)
{ return owner && atomic_load(&owner->failed); }
#endif
