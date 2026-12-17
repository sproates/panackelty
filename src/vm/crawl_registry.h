#ifndef PANACKELTY_CRAWL_REGISTRY_H
#define PANACKELTY_CRAWL_REGISTRY_H
#include "vm.h"
typedef struct VMCrawlRegistry VMCrawlRegistry;
Value *vm_crawl_registry_call(VM *, int operation, Value **, VMSchemaHandle *);
void vm_crawl_registries_destroy(VM *);
VMCrawlRegistry *vm_crawl_registry_claim(const VM *, Value *, size_t requests, const char **);
/* take returns an owned snapshot without advancing. Commit synchronously once
 * after invocation admission succeeds (including subsequent start failure).
 * Failed admission retains the request in pending accounting. */
bool vm_crawl_registry_take(VMCrawlRegistry *, Function **, Value **);
void vm_crawl_registry_commit(VMCrawlRegistry *);
void vm_crawl_registry_close(VMCrawlRegistry *);
#endif
