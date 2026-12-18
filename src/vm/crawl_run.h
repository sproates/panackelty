#ifndef PANACKELTY_CRAWL_RUN_H
#define PANACKELTY_CRAWL_RUN_H
#include "vm.h"
/* Source bridge owns one route, one sink callback and explicit finalisation.
 * Poll performs bounded bytecode work; destruction quiesces the sink before
 * resolving an outstanding submission as unknown. Program outlives bridge. */
typedef struct VMCrawlRun VMCrawlRun;
VMCrawlRun *vm_crawl_run_create(const VM *, Value **, VMSchemaHandle *, bool network,
    bool filesystem, bool console, const char **);
VMCrawlRun *vm_crawl_batch_create(const VM *, Value **, VMSchemaHandle *, bool network,
    bool filesystem, bool console, const char **);
bool vm_crawl_run_poll(VMCrawlRun *);
bool vm_crawl_run_idle(const VMCrawlRun *);
Value *vm_crawl_run_result(const VMCrawlRun *);
const char *vm_crawl_run_error(const VMCrawlRun *);
void vm_crawl_run_destroy(VMCrawlRun *);
VMCrawlRun *vm_crawl_schedule_create(const VM *, Value **, VMSchemaHandle *, bool, bool, bool, const char **);
VMCrawlRun *vm_crawl_routes_create(const VM *, Value **, VMSchemaHandle *, bool, bool, bool, const char **);
#endif
