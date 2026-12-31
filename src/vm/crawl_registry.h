#ifndef PANACKELTY_CRAWL_REGISTRY_H
#define PANACKELTY_CRAWL_REGISTRY_H
#include "vm.h"
typedef struct VMCrawlRegistry VMCrawlRegistry;
Value *vm_crawl_registry_call(VM *, int operation, Value **, VMSchemaHandle *);
void vm_crawl_registries_destroy(VM *);
VMCrawlRegistry *vm_crawl_registry_claim(const VM *, Value *, size_t requests, const char **);
/* take returns an owned handler reference and context snapshot without advancing. Commit synchronously once
 * after invocation admission succeeds (including subsequent start failure).
 * Failed admission retains the request in pending accounting. */
bool vm_crawl_registry_take(VMCrawlRegistry *, Value **, Value **);
void vm_crawl_registry_commit(VMCrawlRegistry *);
void vm_crawl_registry_close(VMCrawlRegistry *);

/* Shared by pages/callbacks in one crawl; owned by its run/schedule. */
typedef struct VMCrawlPacing VMCrawlPacing;
VMCrawlPacing *vm_crawl_pacing_create(void);
void vm_crawl_pacing_destroy(VMCrawlPacing *);
void vm_crawl_pacing_close(VMCrawlPacing *);
void vm_crawl_pacing_forget(VM *);
Value *vm_crawl_pacing_until(VM *, Value **, VMSchemaHandle *);
Value *vm_crawl_pacing_call(VM *, Value **, VMSchemaHandle *);
#endif
