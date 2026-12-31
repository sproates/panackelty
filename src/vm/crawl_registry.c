#include "platform.h"
#include "crawl_registry.h"
#include <time.h>
#include "snapshot.h"
#include "typed_native.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct { Value *handler; VMSchemaHandle *context; } Route;
typedef struct { char *key; size_t key_size, route; uint64_t hash; Value *context; } Request;
struct VMCrawlRegistry {
    Value *anchor;
    VMSchemaHandle *item;
    Route routes[16];
    Request *requests;
    size_t *index, index_size;
    VMSnapshotBudget *contexts;
    size_t route_limit, request_limit, key_limit, key_bytes, route_count, count, head;
    bool frozen, closed;
    struct VMCrawlRegistry *next;
};
static Value *result_value(VMSchemaHandle *type, Value *value, bool success)
{
    Value *result=NULL;
    if (value) vm_schema_variant_create(type,success?0:1,&value,1,&result);
    release(value);
    return result;
}
static Value *failure(VMSchemaHandle *type,const char *message)
{ return result_value(type,value_data(V_STR,(const uint8_t *)message,strlen(message)),false); }
static Value *record(VMSchemaHandle *type,Value **fields,size_t count)
{
    Value *result=NULL;
    bool ready=true;
    for(size_t i=0;i<count;i++) if(!fields[i]) ready=false;
    if(ready) vm_schema_record_create(type,fields,count,&result);
    for(size_t i=0;i<count;i++) release(fields[i]);
    return result;
}
static VMCrawlRegistry *lookup(const VM *vm,Value *registry)
{
    if(!registry || registry->kind!=V_RECORD || registry->as.named.count!=1) return NULL;
    Value *anchor=registry->as.named.values[0];
    VMSchemaHandle *type=value_schema(registry);
    if(!type) return NULL;
    for(VMCrawlRegistry *r=vm->crawl_registries;r;r=r->next) if(r->anchor==anchor) {
        bool same=false;
        if(vm_schema_handle_equal(r->item,vm_schema_handle_argument(type,0),&same)==SCHEMA_OK && same) return r;
        return NULL;
    }
    return NULL;
}
void vm_crawl_registry_close(VMCrawlRegistry *r)
{
    if(!r || r->closed) return;
    r->closed=true;
    for(size_t i=0;i<r->count;i++) { release(r->requests[i].context); free(r->requests[i].key); }
    for(size_t i=0;i<r->route_count;i++) { release(r->routes[i].handler); vm_schema_handle_release(r->routes[i].context); }
    memset(r->routes,0,sizeof(r->routes));
    free(r->requests); r->requests=NULL;
    free(r->index); r->index=NULL;
    vm_snapshot_budget_close(r->contexts); vm_snapshot_budget_release(r->contexts); r->contexts=NULL;
}
void vm_crawl_registries_destroy(VM *vm)
{
    if(vm->crawl_registries_borrowed) return;
    VMCrawlRegistry *r=vm->crawl_registries;
    vm->crawl_registries=NULL;
    while(r) {
        VMCrawlRegistry *next=r->next;
        vm_crawl_registry_close(r);
        release(r->anchor); vm_schema_handle_release(r->item); vm_snapshot_budget_release(r->contexts);
        free(r->requests); free(r); r=next;
    }
}
static Value *create(VM *vm,Value *limits,VMSchemaHandle *type)
{
    if(vm->crawl_registries_borrowed) return failure(type,"cannot create a registry inside a crawl callback");
    if(limits->kind!=V_RECORD || limits->as.named.count!=6) return failure(type,"invalid registry limits");
    size_t n[6],bound[]={16,4096,16777216,16777216,4096,1048576};
    for(size_t i=0;i<6;i++) if(!value_index(limits->as.named.values[i],&n[i]) || !n[i] || n[i]>bound[i]) return failure(type,"registry limits exceed runtime bounds");
    size_t owners=0,active=0;
    for(VMCrawlRegistry *r=vm->crawl_registries;r;r=r->next) { owners++; if(!r->closed) active++; }
    if(active==16 || owners==4096) return failure(type,"registry owner limit reached");
    VMSchemaHandle *payload=vm_schema_handle_argument(type,0), *anchor_type=NULL;
    VMSchemaHandle *item=vm_schema_handle_argument(payload,0);
    if(!vm_schema_snapshot_eligible(item)) return failure(type,"crawl item type is not transport eligible");
    if(vm_schema_record_field(payload,0,&anchor_type)!=SCHEMA_OK) return NULL;
    Value *unit=value_unit(), *anchor=NULL;
    VMSchemaStatus status=vm_schema_state_create(anchor_type,unit,&anchor);
    release(unit); vm_schema_handle_release(anchor_type);
    if(status!=SCHEMA_OK) return NULL;
    VMCrawlRegistry *r=calloc(1,sizeof(*r));
    if(!r) { release(anchor); return NULL; }
    r->anchor=anchor; r->route_limit=n[0]; r->request_limit=n[1]; r->key_limit=n[3];
    r->contexts=vm_snapshot_budget_create(n[2],n[4],n[5]);
    r->requests=calloc(n[1],sizeof(*r->requests));
    r->index_size=2; while(r->index_size<n[1]*2) r->index_size*=2;
    r->index=calloc(r->index_size,sizeof(*r->index));
    if(!r->contexts || !r->requests || !r->index || !vm_schema_handle_retain(item)) {
        vm_snapshot_budget_release(r->contexts); free(r->requests); free(r->index); release(anchor); free(r); return NULL;
    }
    r->item=item;
    Value *fields[]={retain(anchor)};
    Value *out=result_value(type,record(payload,fields,1),true);
    if(!out) {
        vm_snapshot_budget_release(r->contexts); free(r->requests); free(r->index); release(anchor); vm_schema_handle_release(item); free(r); return NULL;
    }
    r->next=vm->crawl_registries; vm->crawl_registries=r;
    return out;
}
/* Only immutable data crosses the route boundary. Each capture is snapshotted
 * under the shared retained-byte budget and per-value node/work limits. Calls
 * retain their resolved type environment, never the registering stack frame. */
static VMSnapshotStatus snapshot_handler(VMSnapshotBudget *budget, Value *handler, Value **out)
{
    *out = NULL;
    size_t count = handler->as.named.count;
    VMSchemaCall *call = handler->as.named.schema_call;
    if (!call) { *out = retain(handler); return SNAPSHOT_OK; }
    if (count > VM_SCHEMA_MAX_ARITY) return SNAPSHOT_INVALID;
    for (size_t i = 0; i < count; i++)
        if (!vm_schema_snapshot_eligible(vm_schema_call_parameter(call, i))) return SNAPSHOT_INVALID;
    Value *captures[VM_SCHEMA_MAX_ARITY] = {0};
    VMSnapshotStatus status = SNAPSHOT_OK;
    for (size_t i = 0; i < count && status == SNAPSHOT_OK; i++)
        status = vm_snapshot_create(budget, vm_schema_call_parameter(call, i),
                                    handler->as.named.values[i], &captures[i]);
    if (status == SNAPSHOT_OK) {
        VMSchemaStatus created = vm_schema_closure_create(value_schema(handler), call,
            handler->as.named.name, captures, count, out);
        if (created != SCHEMA_OK)
            status = created == SCHEMA_NO_MEMORY ? SNAPSHOT_NO_MEMORY :
                     created == SCHEMA_LIMIT ? SNAPSHOT_LIMIT : SNAPSHOT_INVALID;
    }
    for (size_t i = 0; i < count; i++) release(captures[i]);
    return status;
}

static Value *register_route(VM *vm,Value **a,VMSchemaHandle *type)
{
    VMCrawlRegistry *r=lookup(vm,a[0]);
    if(!r || r->closed || r->frozen) return failure(type,"crawl registration is closed or foreign");
    if(r->route_count==r->route_limit) return failure(type,"crawl route limit reached");
    VMCallable handler=vm_resolve_callable(vm,a[1],2);
    VMSchemaHandle *h=value_schema(a[1]);
    if(!handler.function || !handler.closure)
        return failure(type,"invalid crawl route callable");
    VMSchemaHandle *context=vm_schema_handle_argument(h,0), *endpoint=vm_schema_handle_argument(h,1);
    bool same=false;
    if(vm_schema_handle_equal(r->item,vm_schema_handle_argument(endpoint,0),&same)!=SCHEMA_OK || !same || !vm_schema_snapshot_eligible(context))
        return failure(type,"crawl context or item type is not transport eligible");
    Value *owned = NULL;
    VMSnapshotStatus copied = snapshot_handler(r->contexts, handler.closure, &owned);
    if (copied == SNAPSHOT_NO_MEMORY) return NULL;
    if (copied != SNAPSHOT_OK) return failure(type, copied == SNAPSHOT_INVALID ?
        "crawl route capture is not transport eligible" : "crawl route capture limit reached");
    if(!vm_schema_handle_retain(context)) { release(owned); return NULL; }
    Value *fields[]={retain(a[0]),value_size(r->route_count)};
    Value *out=result_value(type,record(vm_schema_handle_argument(type,0),fields,2),true);
    if(!out) { release(owned); vm_schema_handle_release(context); return NULL; }
    r->routes[r->route_count++]=(Route){owned,context};
    return out;
}
static Value *admission(VMSchemaHandle *type,bool accepted,size_t id)
{
    Value *fields[]={value_bool(accepted),value_size(id)};
    return result_value(type,record(vm_schema_handle_argument(type,0),fields,2),true);
}
static Value *submit(VM *vm,Value **a,VMSchemaHandle *type)
{
    if(a[0]->kind!=V_RECORD || a[0]->as.named.count!=2) return failure(type,"invalid crawl route");
    VMCrawlRegistry *r=lookup(vm,a[0]->as.named.values[0]);
    size_t route;
    if(!r || r->closed || !value_index(a[0]->as.named.values[1],&route) || route>=r->route_count)
        return failure(type,"crawl route is closed or foreign");
    if(vm->crawl_active_registry && vm->crawl_active_registry!=r) return failure(type,"crawl route belongs to another running registry");
    VMSchemaHandle *route_type=value_schema(a[0]);
    bool same=false;
    if(vm_schema_handle_equal(vm_schema_handle_argument(route_type,0),r->routes[route].context,&same)!=SCHEMA_OK || !same)
        return failure(type,"crawl route context mismatch");
    size_t bytes=64;
    for(size_t i=1;i<=3;i++) {
        if(a[i]->kind!=V_STR || a[i]->as.bytes.length>8192) return failure(type,"crawl identity component exceeds 8192 bytes");
        bytes+=a[i]->as.bytes.length;
    }
    if(!a[1]->as.bytes.length || !a[2]->as.bytes.length) return failure(type,"crawl address and policy must be nonempty");
    char *key=malloc(bytes);
    if(!key) return NULL;
    size_t used=(size_t)snprintf(key,bytes,"%zu;",route);
    for(size_t i=1;i<=3;i++) {
        size_t n=a[i]->as.bytes.length;
        used+=(size_t)snprintf(key+used,bytes-used,"%zu:",n);
        memcpy(key+used,a[i]->as.bytes.data,n); used+=n;
    }
    uint64_t hash=UINT64_C(14695981039346656037);
    for(size_t i=0;i<used;i++) { hash^=(unsigned char)key[i]; hash*=UINT64_C(1099511628211); }
    size_t slot=(size_t)hash & (r->index_size-1);
    while(r->index[slot]) {
        size_t i=r->index[slot]-1;
        if(r->requests[i].hash==hash && r->requests[i].key_size==used && !memcmp(r->requests[i].key,key,used)) {
            free(key); return admission(type,false,i);
        }
        slot=(slot+1)&(r->index_size-1);
    }
    if(r->count==r->request_limit || bytes>r->key_limit-r->key_bytes) { free(key); return failure(type,"crawl processing ledger limit reached"); }
    Value *context=NULL;
    VMSnapshotStatus copied=vm_snapshot_create(r->contexts,r->routes[route].context,a[4],&context);
    if(copied!=SNAPSHOT_OK) { free(key); return failure(type,copied==SNAPSHOT_INVALID?"crawl context is not transport eligible":"crawl pending context limit reached"); }
    Value *out=admission(type,true,r->count);
    if(!out) { free(key); release(context); return NULL; }
    r->requests[r->count]=(Request){key,used,route,hash,context};
    r->index[slot]=++r->count; r->key_bytes+=bytes;
    return out;
}
Value *vm_crawl_registry_call(VM *vm,int operation,Value **a,VMSchemaHandle *type)
{
    if(!typed_crawl_registry_arguments(a,type,operation)) return failure(type,"invalid typed crawl registry contract");
    if(operation==4) {
        VMCrawlRegistry *r=lookup(vm,a[0]);
        if(!r) return failure(type,"foreign crawl registry");
        Value *fields[]={value_size(r->route_count),value_size(r->count),value_size(r->head),value_size(r->count-r->head),value_bool(r->closed)};
        Value *out=result_value(type,record(vm_schema_handle_argument(type,0),fields,5),true);
        if(!out) vm->error="native VM out of memory";
        return out;
    }
    Value *result=operation==0?create(vm,a[0],type):operation==1?register_route(vm,a,type):submit(vm,a,type);
    if(!result) vm->error="native VM out of memory";
    return result;
}
VMCrawlRegistry *vm_crawl_registry_claim(const VM *vm,Value *registry,size_t requests,const char **error)
{
    VMCrawlRegistry *r=lookup(vm,registry);
    if(!r || r->closed || r->frozen) { *error="crawl registry is closed, running or foreign"; return NULL; }
    if(!r->route_count || requests<r->request_limit) { *error="schedule must cover registry request bound and at least one route"; vm_crawl_registry_close(r); return NULL; }
    r->frozen=true; return r;
}
bool vm_crawl_registry_take(VMCrawlRegistry *r,Value **handler,Value **context)
{
    if(!r || r->closed || !r->frozen || r->head==r->count) return false;
    Request *request=&r->requests[r->head];
    *handler=retain(r->routes[request->route].handler); *context=retain(request->context);
    return true;
}

void vm_crawl_registry_commit(VMCrawlRegistry *r)
{
    if(!r || r->head==r->count) return;
    if(!r->closed) { release(r->requests[r->head].context); r->requests[r->head].context=NULL; }
    r->head++;
}

/* Cooperative tasks claim a start slot immediately before opening HTTP. Waiting
 * callers reserve nothing; source timers recheck the gate after waking. */
typedef struct CrawlWaiter { VM *owner; uint64_t deadline; struct CrawlWaiter *next; } CrawlWaiter;
typedef struct CrawlSiteClock { char *origin; size_t length, interval; uint64_t next;
    CrawlWaiter *waiters; struct CrawlSiteClock *link; } CrawlSiteClock;
struct VMCrawlPacing { CrawlSiteClock *sites; size_t count, waiting; bool closed; };
VMCrawlPacing *vm_crawl_pacing_create(void) { return calloc(1,sizeof(VMCrawlPacing)); }
/* VM addresses are borrowed only for the lifetime of their execution. */
void vm_crawl_pacing_forget(VM *vm)
{
    VMCrawlPacing *p=vm->crawl_pacing;
    if(!p) return;
    for(CrawlSiteClock *s=p->sites;s;s=s->link) {
        CrawlWaiter **at=&s->waiters;
        while(*at) {
            CrawlWaiter *w=*at;
            if(w->owner==vm) { *at=w->next; free(w); p->waiting--; }
            else at=&w->next;
        }
    }
}
void vm_crawl_pacing_close(VMCrawlPacing *p) { if(p) p->closed=true; }
void vm_crawl_pacing_destroy(VMCrawlPacing *p)
{
    if(!p) return;
    CrawlSiteClock *site=p->sites;
    while(site) { CrawlSiteClock *next=site->link;
        while(site->waiters) { CrawlWaiter *w=site->waiters; site->waiters=w->next; free(w); }
        free(site->origin); free(site); site=next; }
    free(p);
}
static Value *pacing(VM *vm,Value **args,VMSchemaHandle *type,Value *until)
{
    size_t interval;
    if(!vm->crawl_pacing) return failure(type,"site pacing requires an active crawl run");
    if(vm->crawl_pacing->closed) return failure(type,"crawl pacing is closed");
    if(!args || !args[0] || args[0]->kind!=V_STR || !args[1] || args[1]->kind!=V_NAT ||
       !value_index(args[1],&interval) || interval>60000 || !args[0]->as.bytes.length ||
       args[0]->as.bytes.length>8192 || memchr(args[0]->as.bytes.data,0,args[0]->as.bytes.length))
        return failure(type,"invalid crawl pacing policy");
    struct timespec now;
    if(clock_gettime(CLOCK_MONOTONIC,&now) || now.tv_sec<0 || (uint64_t)now.tv_sec>UINT64_MAX/1000000000ULL)
        { vm_crawl_pacing_forget(vm); return failure(type,"crawl clock unavailable"); }
    uint64_t tick=(uint64_t)now.tv_sec*1000000000ULL+(uint64_t)now.tv_nsec;
    uint64_t distance=(uint64_t)interval*1000000ULL;
    if(tick>UINT64_MAX-distance) { vm_crawl_pacing_forget(vm); return failure(type,"crawl clock overflow"); }
    uint64_t deadline=UINT64_MAX;
    if(until) {
        if(until->kind!=V_INSTANT) return failure(type,"invalid crawl pacing deadline");
        const PnBigInt *n=&until->as.integer;
        if(n->sign<0) deadline=0;
        else {
            /* Big integers use base 10^9 limbs. Saturate remote future deadlines
             * at the monotonic clock ceiling, independently of size_t width. */
            deadline=0;
            for(size_t i=n->len;i-- > 0;) {
                if(deadline>(UINT64_MAX-n->limbs[i])/1000000000ULL) { deadline=UINT64_MAX; break; }
                deadline=deadline*1000000000ULL+n->limbs[i];
            }
        }

        if(deadline<=tick) {
            vm_crawl_pacing_forget(vm);
            return failure(type,"crawl site deadline expired");
        }
    }
    VMCrawlPacing *p=vm->crawl_pacing;
    CrawlSiteClock *site=p->sites;
    size_t length=args[0]->as.bytes.length;
    while(site && (site->length!=length || memcmp(site->origin,args[0]->as.bytes.data,length))) site=site->link;
    if(!site) {
        if(p->count==64) return failure(type,"crawl origin pacing capacity exceeded");
        site=calloc(1,sizeof(*site));
        if(!site) return NULL;
        site->origin=malloc(length);
        if(!site->origin) { free(site); return NULL; }
        memcpy(site->origin,args[0]->as.bytes.data,length); site->length=length; site->interval=interval;
        site->link=p->sites; p->sites=site; p->count++;
    }
    if(site->interval!=interval) return failure(type,"conflicting pacing intervals for one origin");
    CrawlWaiter **at=&site->waiters, *own=NULL;
    while(*at) {
        CrawlWaiter *w=*at;
        if(w->deadline<=tick) { *at=w->next; free(w); p->waiting--; }
        else { if(w->owner==vm) own=w; at=&w->next; }
    }
    if(until && (!own || own->deadline!=deadline)) {
        vm_crawl_pacing_forget(vm);
        own=NULL;
        if(p->waiting==1024) return failure(type,"crawl pacing waiter capacity exceeded");
        own=calloc(1,sizeof(*own));
        if(!own) return NULL;
        own->owner=vm; own->deadline=deadline;
        at=&site->waiters;
        while(*at) at=&(*at)->next;
        *at=own; p->waiting++;
    }
    size_t wait=site->next>tick ? (size_t)((site->next-tick+999999)/1000000) : 0;
    /* Legacy callers cannot bypass deadline-aware waiters either. A head that
     * wakes late still gets its turn, without reserving a future start slot. */
    if(site->waiters && site->waiters!=own && !wait) wait=1;
    if(until && (uint64_t)wait*1000000 >= deadline-tick) {
        vm_crawl_pacing_forget(vm);
        return failure(type,"crawl site deadline expired");
    }
    Value *out=result_value(type,value_size(wait),true);
    if(out && !wait) {
        site->next=tick+distance;
        if(own) vm_crawl_pacing_forget(vm);
    }
    return out;
}
Value *vm_crawl_pacing_call(VM *vm,Value **args,VMSchemaHandle *type)
{ return pacing(vm,args,type,NULL); }
Value *vm_crawl_pacing_until(VM *vm,Value **args,VMSchemaHandle *type)
{
    Value *out=args && args[2] ? pacing(vm,args,type,args[2]) : failure(type,"invalid crawl pacing deadline");
    if(!out || !strcmp(out->as.named.name,"Error")) vm_crawl_pacing_forget(vm);
    return out;
}
