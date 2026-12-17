#ifndef PANACKELTY_CRAWL_SCHEDULE_H
#define PANACKELTY_CRAWL_SCHEDULE_H
#include "vm.h"
typedef struct VMCrawlSchedule VMCrawlSchedule;
VMCrawlSchedule *vm_crawl_schedule_new(const VM *, Value **, VMSchemaHandle *, bool, bool, bool, const char **);
bool vm_crawl_schedule_poll(VMCrawlSchedule *);
bool vm_crawl_schedule_idle(const VMCrawlSchedule *);
Value *vm_crawl_schedule_result(const VMCrawlSchedule *);
const char *vm_crawl_schedule_error(const VMCrawlSchedule *);
void vm_crawl_schedule_destroy(VMCrawlSchedule *);
VMCrawlSchedule *vm_crawl_routes_new(const VM *, Value **, VMSchemaHandle *, bool, bool, bool, const char **);
#endif
