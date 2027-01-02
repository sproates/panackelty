#ifdef NDEBUG
#undef NDEBUG
#endif
#include "snapshot.h"
#include "state.h"
#include "worker_queue.h"
#include "value.h"
#include "render.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef PANACK_TEST_INJECT
#include "fault_injection.h"
#endif

typedef struct { VMSchemaBudget *budget; VMSchemaOwner *owner; VMSchemaHandle *types[23]; } Fixture;
static Fixture fixture(void)
{
    Fixture f = {0};
    VMSchemaType types[23];
    for (uint32_t i = 0; i < 12; i++) types[i] = (VMSchemaType){SCHEMA_CORE,i,VM_SCHEMA_CLOSED,0,0};
    types[12] = (VMSchemaType){SCHEMA_PARAMETER,0,0,0,0};
    types[13] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,0,1};
    types[14] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,1,1};
    types[15] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_MAP,VM_SCHEMA_CLOSED,2,2};
    types[16] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_SET,VM_SCHEMA_CLOSED,4,1};
    types[17] = (VMSchemaType){SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,5,1};
    types[18] = (VMSchemaType){SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,6,1};
    types[19] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,7,1};
    types[20] = (VMSchemaType){SCHEMA_PARAMETER,0,1,0,0};
    types[21] = (VMSchemaType){SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,8,1};
    types[22] = (VMSchemaType){SCHEMA_COLLECTION,SCHEMA_MAP,VM_SCHEMA_CLOSED,9,2};
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE,"","","main","Pair",0,0,2, false},
        {SCHEMA_STANDALONE,"","","main","Choice",1,0,0, false}};
    VMSchemaField fields[] = {{"left",12},{"right",12}};
    uint32_t arguments[] = {0,5,0,5,0,5,13,17,0,0,1}, binders[] = {1,1}, payloads[] = {20};
    VMSchemaInput input = {records,2,types,23,arguments,11,fields,2,binders,2};
    VMSchemaEnum group = {1,0,2};
    VMSchemaVariant variants[] = {{"None",0,0},{"Some",0,1}};
    VMSchemaVariants choices = {&group,1,variants,2,payloads,1};
    VMSchemaFunctions functions = {0};
    VMSchemaStatus status;
    f.budget = vm_schema_budget_create(SIZE_MAX); assert(f.budget);
    f.owner = vm_schema_owner_create_full(f.budget,&input,&functions,&choices,&status);
    assert(f.owner && status == SCHEMA_OK);
    for (uint32_t i=0;i<23;i++) if(i!=12 && i!=20)
        assert(vm_schema_resolve(f.owner,i,VM_SCHEMA_CLOSED,NULL,0,&f.types[i])==SCHEMA_OK);
    return f;
}
static void dispose(Fixture *f)
{
    for(size_t i=0;i<23;i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->owner);
    assert(!vm_schema_budget_used(f->budget)); vm_schema_budget_release(f->budget);
}
static VMSnapshotBudget *budget(size_t limit) {
    VMSnapshotBudget *b=vm_snapshot_budget_create(limit,256,65536);assert(b);return b;
}
static void equivalent(VMSchemaHandle *type,Value *source)
{
    VMSnapshotBudget *b=budget(SIZE_MAX);Value *copy=NULL;
    assert(vm_snapshot_create(b,type,source,&copy)==SNAPSHOT_OK);
    assert(copy && copy!=source && value_snapshot(copy) && copy->refs!=SIZE_MAX);
    if(source->kind==V_RANGE) {
        assert(!pn_big_compare(&source->as.range.start,&copy->as.range.start));
        assert(!pn_big_compare(&source->as.range.end,&copy->as.range.end));
    } else assert(value_equal(source,copy)==VALUE_EQUAL);
    Buffer left={0},right={0};assert(render(&left,source,false)&&render(&right,copy,false));
    assert(left.length==right.length&&!memcmp(left.data,right.data,left.length));
    free(left.data);free(right.data);
    size_t charge=vm_snapshot_budget_used(b);assert(charge>=sizeof(ExtendedValue));
    release(copy);assert(!vm_snapshot_budget_used(b));vm_snapshot_budget_release(b);
    b=budget(charge-1);copy=(Value*)1;
    assert(vm_snapshot_create(b,type,source,&copy)==SNAPSHOT_LIMIT&&!copy&&!vm_snapshot_budget_used(b));
    vm_snapshot_budget_release(b);
    b=budget(charge);assert(vm_snapshot_create(b,type,source,&copy)==SNAPSHOT_OK);
    assert(vm_snapshot_budget_used(b)==charge);release(copy);vm_snapshot_budget_release(b);
}
static void scalars(Fixture *f)
{
    for(size_t i=0;i<12;i++) {
        Value *v=NULL;
        switch(i) {
        case SCHEMA_NAT: case SCHEMA_INT: case SCHEMA_DURATION: case SCHEMA_INSTANT:
            v=value_size(123456789);v->kind=i==SCHEMA_NAT?V_NAT:i==SCHEMA_INT?V_INT:i==SCHEMA_DURATION?V_DURATION:V_INSTANT;break;
        case SCHEMA_DEC:
            v=value_new(V_DEC);assert(v);assert(pn_big_from_u64(&v->as.decimal.coefficient,0));v->as.decimal.negative_zero=true;v->as.decimal.exponent=-7;break;
        case SCHEMA_RAT:
            v=value_new(V_RAT);assert(v);assert(pn_big_from_u64(&v->as.rational.numerator,1));assert(pn_big_from_u64(&v->as.rational.denominator,3));break;
        case SCHEMA_BOOL:v=value_bool(true);break;
        case SCHEMA_UNIT:v=value_unit();break;
        case SCHEMA_STR:v=value_data(V_STR,(const uint8_t*)"a\0b",3);break;
        case SCHEMA_BYTES:v=value_data(V_BYTES,(const uint8_t*)"\377\0",2);break;
        case SCHEMA_PATH:v=value_data(V_PATH,(const uint8_t*)"/\377",2);break;
        case SCHEMA_RANGE:
            v=value_new(V_RANGE);assert(v);assert(pn_big_from_u64(&v->as.range.start,0));assert(pn_big_from_u64(&v->as.range.end,UINT64_MAX));break;
        }
        assert(v);equivalent(f->types[i],v);release(v);
    }
}
static void sharing(Fixture *f)
{
    Value *text=value_data(V_STR,(const uint8_t*)"text",4),*pair=NULL;assert(text);
    Value *fields[]={text,text};assert(vm_schema_record_create(f->types[17],fields,2,&pair)==SCHEMA_OK);
    equivalent(f->types[17],pair);
    VMSnapshotBudget *b=budget(SIZE_MAX);Value *copy=NULL;
    assert(vm_snapshot_create(b,f->types[17],pair,&copy)==SNAPSHOT_OK);
    Value *child=retain(copy->as.named.values[0]);
    assert(child==copy->as.named.values[1]&&child!=text);
    assert(!value_extended(text) && value_schema(pair) && !value_snapshot(pair));
    assert(value_schema(copy) == value_schema(pair) && value_snapshot(copy));
    assert(!value_schema(child) && value_snapshot(child) == value_snapshot(copy));
    size_t charged=vm_snapshot_budget_used(b);
    VMSnapshotBudget *scalar=budget(SIZE_MAX);Value *unit=NULL;
    assert(vm_snapshot_create(scalar,f->types[8],value_unit(),&unit)==SNAPSHOT_OK);
    size_t reservation=vm_snapshot_budget_used(scalar)-sizeof(ExtendedValue);
    size_t expected=reservation+2*sizeof(ExtendedValue)+5+5+5+6+2*sizeof(char*)+2*sizeof(Value*);
    assert(charged==expected);release(unit);vm_snapshot_budget_release(scalar);
    release(copy);release(pair);release(text);
    assert(vm_snapshot_budget_used(b)==charged);
    vm_snapshot_budget_close(b);copy=(Value*)1;
    assert(vm_snapshot_create(b,f->types[5],child,&copy)==SNAPSHOT_CLOSED&&!copy);
    assert(child->as.bytes.length==4);release(child);assert(!vm_snapshot_budget_used(b));vm_snapshot_budget_release(b);
    // The reservation itself keeps the accounting owner alive after external release.
    b=budget(SIZE_MAX);assert(vm_snapshot_create(b,f->types[8],value_unit(),&copy)==SNAPSHOT_OK);
    vm_snapshot_budget_close(b);vm_snapshot_budget_release(b);assert(copy->kind==V_UNIT);release(copy);
    Value *one=value_size(1),*choice=NULL;assert(one);
    assert(vm_schema_variant_create(f->types[21], 1, &one, 1, &choice) == SCHEMA_OK);
    equivalent(f->types[21], choice);
    release(choice);
    release(one);
}

static void retained_holder_lifetimes(Fixture *f)
{
    for (size_t state_last = 0; state_last < 2; state_last++) {
        Value *text = value_data(V_STR, (const uint8_t *)"retained", 8), *root = NULL;
        assert(text);
        Value *fields[] = {text, text};
        assert(vm_schema_record_create(f->types[17], fields, 2, &root) == SCHEMA_OK);
        VMSnapshotBudget *b = budget(SIZE_MAX);
        Value *copy = NULL;
        assert(vm_snapshot_create(b, f->types[17], root, &copy) == SNAPSHOT_OK);
        size_t charge = vm_snapshot_budget_used(b);
        assert(charge && copy != root && value_snapshot(copy));
        Value *child = copy->as.named.values[0]; /* Borrowed, never an extra holder. */
        assert(child != text && child == copy->as.named.values[1] && value_snapshot(child));
        StateStatus status;
        Value *cell = state_create(child, &status);
        assert(cell && cell->kind == V_STATE && status == STATE_OK);
        Value *empty = value_sequence(V_ARRAY, NULL, 0);
        assert(empty);
        Value *prefix = value_array_append(empty, child);
        assert(prefix && prefix->kind == V_ARRAY && prefix->as.sequence.count == 1);
        Value *suffix = value_size(17);
        assert(suffix);
        Value *extension = value_array_append(prefix, suffix);
        assert(extension && extension->as.sequence.count == 2);
        release(extension);
        release(suffix);
        release(empty);
        release(copy);
        release(root);
        release(text);
        assert(vm_snapshot_budget_used(b) == charge);
        assert(prefix->as.sequence.items[0] == child);
        Value *read = state_read(cell, &status);
        assert(status == STATE_OK && read == child && read->as.bytes.length == 8 &&
               !memcmp(read->as.bytes.data, "retained", 8));
        release(read);
        if (state_last) {
            release(prefix);
            assert(vm_snapshot_budget_used(b) == charge);
            read = state_read(cell, &status);
            assert(status == STATE_OK && read == child && value_snapshot(read) &&
                   read->as.bytes.length == 8 && !memcmp(read->as.bytes.data, "retained", 8));
            release(read);
            assert(vm_snapshot_budget_used(b) == charge);
            release(cell);
        } else {
            release(cell);
            assert(vm_snapshot_budget_used(b) == charge);
            Value *kept = prefix->as.sequence.items[0];
            assert(kept == child && value_snapshot(kept) && kept->as.bytes.length == 8 &&
                   !memcmp(kept->as.bytes.data, "retained", 8));
            release(prefix);
        }
        assert(!vm_snapshot_budget_used(b));
        vm_snapshot_budget_release(b);
    }
}
static void collections(Fixture *f)
{
    Value *one=value_size(1),*empty=value_sequence(V_ARRAY,NULL,0);assert(one&&empty);
    Value *prefix=value_array_append(empty,one);assert(prefix);
    Value *hidden=value_data(V_STR,(const uint8_t*)"hidden",6);assert(hidden);
    Value *extension=value_array_append(prefix,hidden);assert(extension);
    VMSnapshotBudget *b=budget(SIZE_MAX);Value *copy=NULL;
    assert(vm_snapshot_create(b,f->types[13],prefix,&copy)==SNAPSHOT_OK);
    assert(copy->as.sequence.count==1&&!copy->as.sequence.storage);
    assert(copy->as.sequence.items!=prefix->as.sequence.items&&copy->as.sequence.items[0]!=one);
    release(copy);vm_snapshot_budget_release(b);release(extension);release(hidden);release(prefix);release(empty);
    Value *items[64];for(size_t i=0;i<64;i++){items[i]=value_size(i);assert(items[i]);}
    Value *set=value_sequence(V_SET,items,64);assert(set);equivalent(f->types[16],set);
    b=budget(SIZE_MAX);assert(vm_snapshot_create(b,f->types[16],set,&copy)==SNAPSHOT_OK);
    size_t charged=vm_snapshot_budget_used(b);
    for(size_t i=0;i<16;i++){assert(value_collection_find(copy,items[17])==17);assert(value_collection_find(set,items[17])==17);}
    assert(!copy->as.sequence.index&&set->as.sequence.index&&vm_snapshot_budget_used(b)==charged);
    release(copy);release(set);vm_snapshot_budget_release(b);
    Value *text=value_data(V_STR,(const uint8_t*)"x",1),*pairs[]={one,text};assert(text);
    Value *map=value_sequence(V_MAP,pairs,2);assert(map);equivalent(f->types[15],map);release(map);release(text);
    for(size_t i=0;i<64;i++)release(items[i]);
    release(one);
}
static void rejection(Fixture *f)
{
    VMSnapshotBudget *b=budget(SIZE_MAX);Value *out=NULL,*one=value_size(1);assert(one);
    assert(vm_snapshot_create(b,f->types[1],one,&out)==SNAPSHOT_OK);release(out);
    assert(vm_snapshot_create(b,f->types[5],one,&out)==SNAPSHOT_INVALID&&!out);
    Value *aliases[]={one,one},*map=value_sequence(V_MAP,aliases,2);assert(map);
    assert(vm_snapshot_create(b,f->types[22],map,&out)==SNAPSHOT_OK);
    assert(out->as.sequence.items[0]==out->as.sequence.items[1]);release(out);
    assert(vm_snapshot_create(b,f->types[15],map,&out)==SNAPSHOT_INVALID&&!out);release(map);
    Value *cycle=value_sequence(V_ARRAY,&one,1);assert(cycle);cycle->as.sequence.items[0]=cycle;
    assert(vm_snapshot_create(b,f->types[13],cycle,&out)==SNAPSHOT_INVALID&&!out);
    cycle->as.sequence.items[0]=one;release(cycle);
    for(ValueKind kind=V_VOID;kind<=V_WORKER_ENDPOINT;kind++) {
        if(kind==V_RANGE||kind==V_ARRAY||kind==V_RECORD||kind==V_VARIANT||kind==V_MAP||kind==V_SET||kind==V_BYTES)continue;
        Value resource={.refs=1,.kind=kind};
        assert(vm_snapshot_create(b,f->types[0],&resource,&out)==SNAPSHOT_INVALID&&!out);
    }
    Value *odd=value_sequence(V_MAP,&one,1);assert(odd);
    assert(vm_snapshot_create(b,f->types[15],odd,&out)==SNAPSHOT_INVALID&&!out);release(odd);
    assert(!vm_snapshot_budget_used(b));vm_snapshot_budget_release(b);
    b=vm_snapshot_budget_create(SIZE_MAX,1,100);assert(b);
    Value *array=value_sequence(V_ARRAY,&one,1);assert(array);
    assert(vm_snapshot_create(b,f->types[13],array,&out)==SNAPSHOT_LIMIT&&!out);
    vm_snapshot_budget_release(b);b=vm_snapshot_budget_create(SIZE_MAX,2,1);assert(b);
    assert(vm_snapshot_create(b,f->types[13],array,&out)==SNAPSHOT_LIMIT&&!out);
    release(array);release(one);vm_snapshot_budget_release(b);
}
static void shared_schema_limit(Fixture *f)
{
    // Only three physical nodes, but both fields and both phases must check
    // every logical array member. The larger case reaches the limit in copying.
    for(size_t count=16000;count<=17000;count+=1000) {
        Value *one=value_size(1);assert(one);
        Value **items=calloc(count,sizeof(Value*));assert(items);
        for(size_t i=0;i<count;i++)items[i]=one;
        Value *array=value_sequence(V_ARRAY,items,count),*root=NULL;free(items);assert(array);
        Value *fields[]={array,array};assert(vm_schema_record_create(f->types[18],fields,2,&root)==SCHEMA_OK);
        size_t refs=one->refs,array_refs=array->refs,schema=vm_schema_budget_used(f->budget);
        VMSnapshotBudget *b=vm_snapshot_budget_create(SIZE_MAX,32,262144);assert(b);Value *copy=NULL;
        VMSnapshotStatus status=vm_snapshot_create(b,f->types[18],root,&copy);
        if(count==16000){assert(status==SNAPSHOT_OK&&copy);release(copy);}
        else assert(status==SNAPSHOT_LIMIT&&!copy);
        assert(!vm_snapshot_budget_used(b)&&vm_schema_budget_used(f->budget)==schema);
        assert(one->refs==refs&&array->refs==array_refs);
        vm_snapshot_budget_release(b);release(root);release(array);release(one);
    }
}
static void uniform_nominal_snapshot(void)
{
    uint32_t binder=0, argument=1;
    VMSchemaRecord record={SCHEMA_STANDALONE,"","","main","Cell",0,0,1, false};
    VMSchemaField field={"value",0};
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,0,1}};
    VMSchemaInput input={&record,1,types,3,&argument,1,&field,1,&binder,1};
    VMSchemaBudget *schemas=vm_schema_budget_create(SIZE_MAX);assert(schemas);
    VMSchemaStatus status;
    VMSchemaOwner *owner=vm_schema_owner_create(schemas,&input,&status);assert(owner);
    VMSchemaHandle *cell_type=NULL,*array_type=NULL;
    assert(vm_schema_resolve(owner,1,VM_SCHEMA_CLOSED,NULL,0,&cell_type)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,2,VM_SCHEMA_CLOSED,NULL,0,&array_type)==SCHEMA_OK);
    Value *one=value_size(1),*cell=NULL;assert(one);
    assert(vm_schema_record_create(cell_type,&one,1,&cell)==SCHEMA_OK);
    size_t count=32768;
    Value **items=calloc(count,sizeof(*items));assert(items);
    for(size_t i=0;i<count;i++)items[i]=cell;
    Value *source=value_sequence(V_ARRAY,items,count);free(items);assert(source&&source->as.sequence.uniform_nominal);
    VMSnapshotBudget *snapshots=vm_snapshot_budget_create(1048576,3,262144);assert(snapshots);
    size_t before=vm_schema_budget_used(schemas),source_refs=source->refs,cell_refs=cell->refs;
    Value *copy=NULL;
    bool matches=false;
    assert(vm_schema_runtime_check(array_type,source,&matches)==SCHEMA_OK&&matches);
#ifdef PANACK_TEST_INJECT
    fault_reset(0);
#endif
    assert(vm_snapshot_create(snapshots,array_type,source,&copy)==SNAPSHOT_OK);
#ifdef PANACK_TEST_INJECT
    size_t allocations=fault_attempts();
#endif
    assert(copy!=source&&copy->as.sequence.uniform_nominal&&copy->as.sequence.items[0]!=cell);
    assert(value_schema(copy->as.sequence.items[0])==value_schema(cell));
    assert(copy->as.sequence.items[count-1]==copy->as.sequence.items[0]);
    assert(vm_schema_runtime_check(array_type,copy,&matches)==SCHEMA_OK&&matches);
    assert(vm_schema_runtime_check(array_type,source,&matches)==SCHEMA_OK&&matches);
    release(copy);
    assert(!vm_snapshot_budget_used(snapshots)&&vm_schema_budget_used(schemas)==before);
#ifdef PANACK_TEST_INJECT
    for(size_t fail=1;fail<=allocations;fail++) {
        fault_reset(fail);copy=NULL;
        assert(vm_snapshot_create(snapshots,array_type,source,&copy)==SNAPSHOT_NO_MEMORY&&!copy);
        assert(fault_triggered()&&!vm_snapshot_budget_used(snapshots)&&vm_schema_budget_used(schemas)==before);
        assert(source->refs==source_refs&&cell->refs==cell_refs&&source->as.sequence.uniform_nominal);
    }
    fault_reset(0);
#else
    assert(source->refs==source_refs&&cell->refs==cell_refs);
#endif
    assert(vm_snapshot_create(snapshots,array_type,source,&copy)==SNAPSHOT_OK);
    release(source);release(cell);release(one);
    assert(vm_schema_runtime_check(array_type,copy,&matches)==SCHEMA_OK&&matches);
    release(copy);assert(!vm_snapshot_budget_used(snapshots));vm_snapshot_budget_release(snapshots);
    vm_schema_handle_release(array_type);vm_schema_handle_release(cell_type);vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(schemas));vm_schema_budget_release(schemas);
}

static VMQueueTicket received(VMWorkerQueue *queue)
{
    VMQueueTicket receiver,message;
    assert(vm_worker_queue_receive(queue,&receiver)==QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(queue,receiver,&message)==QUEUE_RECEIVED);
    assert(vm_worker_queue_finish_receive(queue,receiver));
    return message;
}
static void typed_queue(Fixture *f)
{
    Value *text=value_data(V_STR,(const uint8_t*)"queue",5),*root=NULL,*copy=NULL;assert(text);
    Value *fields[]={text,text};assert(vm_schema_record_create(f->types[17],fields,2,&root)==SCHEMA_OK);
    VMSnapshotBudget *b=budget(SIZE_MAX);assert(vm_snapshot_create(b,f->types[17],root,&copy)==SNAPSHOT_OK);
    size_t charge=vm_snapshot_budget_used(b);release(copy);vm_snapshot_budget_release(b);
    VMWorkerQueue *q=vm_worker_queue_create_typed(1,1,1,charge,f->types[17],32,512);assert(q);
    assert(vm_worker_queue_snapshot_workspace(q)>0);
    VMQueueTicket first,second,message,receiver;size_t root_refs=root->refs,text_refs=text->refs;
    assert(vm_worker_queue_send(q,(const uint8_t*)"x",1,&first)==QUEUE_INVALID&&!first.id);
    assert(vm_worker_queue_send_value(q,text,&first)==QUEUE_INVALID&&!first.id);
    assert(!vm_worker_queue_usage(q).messages&&!vm_worker_queue_usage(q).bytes);
    Fixture foreign=fixture();Value *other=NULL;
    assert(vm_schema_record_create(foreign.types[17],fields,2,&other)==SCHEMA_OK);
    assert(vm_worker_queue_send_value(q,other,&first)==QUEUE_INVALID&&!first.id);
    assert(!vm_worker_queue_usage(q).messages&&!vm_worker_queue_usage(q).bytes);
    release(other);dispose(&foreign);
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED&&first.id==1);
    assert(root->refs==root_refs&&text->refs==text_refs);
    assert(!vm_worker_queue_value(q,first,&copy)&&!copy);
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_LIMIT&&!second.id);
    message=received(q);assert(message.id==first.id);
    assert(vm_worker_queue_value(q,message,&copy)&&copy!=root);
    Value *child=retain(copy->as.named.values[0]);assert(child!=text&&child==copy->as.named.values[1]);
    const uint8_t *bytes=NULL;size_t length=0;
    assert(!vm_worker_queue_data(q,message,&bytes,&length));
    assert(vm_worker_queue_finish_send(q,first));assert(vm_worker_queue_release(q,message));
    assert(!vm_worker_queue_value(q,message,&copy)&&!copy);
    assert(vm_worker_queue_usage(q).messages==0&&vm_worker_queue_usage(q).bytes==charge);
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_LIMIT&&!second.id);
    release(child);assert(vm_worker_queue_usage(q).bytes==0);
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_COMMITTED&&second.id==3);
    message=received(q);assert(vm_worker_queue_value(q,message,&copy));child=retain(copy->as.named.values[0]);
    assert(!vm_worker_queue_release(q,first));
    vm_worker_queue_destroy(q);
    assert(child->as.bytes.length==5&&!memcmp(child->as.bytes.data,"queue",5));release(child);

    // A waiting receiver sees commitment during synchronous send publication.
    q=vm_worker_queue_create_typed(3,1,2,charge*3,f->types[17],32,512);assert(q);
    assert(vm_worker_queue_receive(q,&receiver)==QUEUE_PENDING);
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED);
    assert(vm_worker_queue_receive_status(q,receiver,&message)==QUEUE_RECEIVED);
    assert(vm_worker_queue_finish_receive(q,receiver));
    assert(vm_worker_queue_finish_send(q,first)&&vm_worker_queue_release(q,message));
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED);
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_PENDING);
    assert(root->refs==root_refs&&text->refs==text_refs);
    assert(vm_worker_queue_usage(q).bytes==charge*2);
    assert(!vm_worker_queue_cancel_send(q,first)&&vm_worker_queue_cancel_send(q,second));
    assert(vm_worker_queue_usage(q).bytes==charge&&vm_worker_queue_usage(q).messages==2);
    assert(vm_worker_queue_finish_send(q,second));
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_PENDING);
    vm_worker_queue_close(q);
    assert(vm_worker_queue_send_status(q,second)==QUEUE_CLOSED&&vm_worker_queue_usage(q).bytes==charge);
    assert(vm_worker_queue_finish_send(q,second));message=received(q);
    assert(vm_worker_queue_finish_send(q,first)&&vm_worker_queue_release(q,message));
    assert(vm_worker_queue_receive(q,&receiver)==QUEUE_CLOSED);assert(vm_worker_queue_finish_receive(q,receiver));
    assert(!vm_worker_queue_usage(q).bytes&&!vm_worker_queue_usage(q).messages);vm_worker_queue_destroy(q);

    q=vm_worker_queue_create_typed(1,1,1,charge,f->types[17],32,512);assert(q);
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED);
    message=received(q);assert(vm_worker_queue_value(q,message,&copy));child=retain(copy->as.named.values[0]);
    vm_worker_queue_abort(q);
    VMQueueTicket disposition;
    assert(!vm_worker_queue_discarded(q,&disposition));
    assert(vm_worker_queue_value(q,message,&copy)&&copy->as.named.values[0]==child);
    assert(vm_worker_queue_send_status(q,first)==QUEUE_COMMITTED&&!vm_worker_queue_cancel_send(q,first));
    assert(vm_worker_queue_finish_send(q,first)&&vm_worker_queue_release(q,message));
    assert(!vm_worker_queue_usage(q).messages&&vm_worker_queue_usage(q).bytes==charge);
    release(child);assert(!vm_worker_queue_usage(q).bytes);vm_worker_queue_destroy(q);

    q=vm_worker_queue_create_typed(3,2,1,charge*3,f->types[17],32,512);assert(q);
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED);
    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_COMMITTED);
    VMQueueTicket pending;assert(vm_worker_queue_send_value(q,root,&pending)==QUEUE_PENDING);
    vm_worker_queue_abort(q);
    assert(vm_worker_queue_send_status(q,pending)==QUEUE_ABORTED);
    assert(vm_worker_queue_finish_send(q,pending));assert(vm_worker_queue_usage(q).bytes==charge*2);
    assert(!vm_worker_queue_release(q,first));
    size_t discarded=0;
    while(vm_worker_queue_discarded(q,&message)) {
        assert(vm_worker_queue_value(q,message,&copy));child=retain(copy->as.named.values[0]);
        assert(vm_worker_queue_finish_send(q,message)&&vm_worker_queue_release(q,message));
        release(child);discarded++;
    }
    assert(discarded==2&&!vm_worker_queue_usage(q).bytes&&!vm_worker_queue_usage(q).messages);
    assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_ABORTED&&!first.id);
    vm_worker_queue_destroy(q);
    VMWorkerQueue *plain=vm_worker_queue_create(1,1,1,16);assert(plain);
    assert(vm_worker_queue_send_value(plain,root,&first)==QUEUE_INVALID&&!first.id);
    assert(!vm_worker_queue_value(plain,(VMQueueTicket){0},&copy)&&!copy);
    vm_worker_queue_destroy(plain);release(root);release(text);
}
#ifdef PANACK_TEST_INJECT
static void sweep(Fixture *f, VMSchemaHandle *type, Value *root)
{
    size_t sites=0,baseline=fault_live(),schema_used=vm_schema_budget_used(f->budget);
    for(size_t failure=0;failure<=sites;failure++) {
        fault_reset(failure);
        VMSnapshotBudget *b=vm_snapshot_budget_create(SIZE_MAX,32,512);
        Value *copy=NULL;
        if(b){VMSnapshotStatus status=vm_snapshot_create(b,type,root,&copy);
            if(status==SNAPSHOT_OK){assert(copy&&!fault_triggered());release(copy);}
            else assert(status==SNAPSHOT_NO_MEMORY&&fault_triggered()&&!copy);
            assert(!vm_snapshot_budget_used(b));vm_snapshot_budget_release(b);
        } else assert(fault_triggered());
        if(!failure)sites=fault_attempts();
        fault_reset(0);assert(fault_live()==baseline&&vm_schema_budget_used(f->budget)==schema_used);
    }
    assert(sites>=5);printf("snapshot allocation failures: %zu checked\n",sites);
}
static void queue_allocation_failures(Fixture *f, Value *root)
{
    size_t sites=0,baseline=fault_live(),schema_used=vm_schema_budget_used(f->budget),refs=root->refs;
    for(size_t failure=0;failure<=sites;failure++) {
        fault_reset(failure);
        VMWorkerQueue *q=vm_worker_queue_create_typed(2,1,1,SIZE_MAX,f->types[17],32,512);
        if(q) {
            VMQueueTicket first,second;
            VMQueueStatus status=vm_worker_queue_send_value(q,root,&first);
            if(status==QUEUE_COMMITTED) {
                status=vm_worker_queue_send_value(q,root,&second);
                if(status!=QUEUE_PENDING) {
                    assert(status==QUEUE_NO_MEMORY&&fault_triggered()&&!second.id);
                    assert(vm_worker_queue_usage(q).messages==1);
                    fault_reset(0);
                    assert(vm_worker_queue_send_value(q,root,&second)==QUEUE_PENDING&&second.id==2);
                }
            } else {
                assert(status==QUEUE_NO_MEMORY&&fault_triggered()&&!first.id);
                assert(!vm_worker_queue_usage(q).messages&&!vm_worker_queue_usage(q).bytes);
                fault_reset(0);
                assert(vm_worker_queue_send_value(q,root,&first)==QUEUE_COMMITTED&&first.id==1);
            }
            vm_worker_queue_destroy(q);
        } else assert(fault_triggered());
        if(!failure)sites=fault_attempts();
        fault_reset(0);
        assert(fault_live()==baseline&&vm_schema_budget_used(f->budget)==schema_used&&root->refs==refs);
    }
    assert(sites>10);printf("typed queue allocation failures: %zu checked\n",sites);
}
static void allocation_failures(Fixture *f)
{
    Value *text=value_data(V_STR,(const uint8_t*)"failure",7),*root=NULL,*one=value_size(1);assert(text&&one);
    Value *fields[]={text,text};assert(vm_schema_record_create(f->types[17],fields,2,&root)==SCHEMA_OK);
    sweep(f,f->types[17],root);queue_allocation_failures(f,root);release(root);
    assert(vm_schema_variant_create(f->types[21],1,&one,1,&root)==SCHEMA_OK);
    sweep(f,f->types[21],root);release(root);
    Value *items[]={one,text};root=value_sequence(V_MAP,items,2);assert(root);
    sweep(f,f->types[15],root);release(root);
    root=value_new(V_RAT);assert(root);
    assert(pn_big_from_u64(&root->as.rational.numerator,1)&&pn_big_from_u64(&root->as.rational.denominator,3));
    sweep(f,f->types[3],root);release(root);
    root=value_new(V_RANGE);assert(root);
    assert(pn_big_from_u64(&root->as.range.start,1)&&pn_big_from_u64(&root->as.range.end,UINT64_MAX));
    sweep(f,f->types[11],root);release(root);
    sweep(f,f->types[8],value_unit());release(text);release(one);
}

#endif
static void phantom_and_recursive_eligibility(void)
{
    /* Marker and Hidden store no T. Loop and Grow do; Spiral grows its unused
     * argument indefinitely at the declaration level. Relay swaps parameters,
     * so its second parameter is stored only after following recursion. */
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE,"","","eligibility","Marker",0,0,1, false},
        {SCHEMA_STANDALONE,"","","eligibility","Box",1,1,1, false},
        {SCHEMA_STANDALONE,"","","eligibility","Loop",2,2,2, false},
        {SCHEMA_STANDALONE,"","","eligibility","Grow",3,4,2, false},
        {SCHEMA_STANDALONE,"","","eligibility","Hidden",4,6,1, false},
        {SCHEMA_STANDALONE,"","","eligibility","Relay",5,7,2, false},
        {SCHEMA_STANDALONE,"","","eligibility","Spiral",6,9,1, false}};
    uint32_t binders[] = {1,1,1,1,1,2,1};
    uint32_t arguments[] = {0,0,0,0,10,9,15,14,17,11,13,12,20,22,23,24};
    VMSchemaType types[80] = {
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,0,2},
        {SCHEMA_STATE,0,VM_SCHEMA_CLOSED,2,1},
        {SCHEMA_ENDPOINT,0,VM_SCHEMA_CLOSED,3,1},
        {SCHEMA_HOST,SCHEMA_HTTP_RESPONSE,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_VOID,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,0,0,0},
        {SCHEMA_PARAMETER,0,1,0,0},
        {SCHEMA_PARAMETER,0,2,0,0},
        {SCHEMA_PARAMETER,0,3,0,0},
        {SCHEMA_PARAMETER,0,4,0,0},
        {SCHEMA_PARAMETER,0,5,0,0},
        {SCHEMA_PARAMETER,1,5,0,0},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,4,1},
        {SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,5,1},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,6,1},
        {SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,7,1},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,8,1},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,9,1},
        {SCHEMA_NOMINAL,5,VM_SCHEMA_CLOSED,10,2},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,12,1},
        {SCHEMA_PARAMETER,0,6,0,0},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,13,1},
        {SCHEMA_NOMINAL,6,VM_SCHEMA_CLOSED,14,1},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,15,1}};
    VMSchemaField fields[] = {{"text",1},{"value",8},{"value",9},{"children",16},
        {"value",10},{"children",18},{"marker",19},{"value",12},{"children",21},{"children",25}};
    uint32_t args[160]; memcpy(args,arguments,sizeof(arguments)); size_t ac=16,tc=26;
    uint32_t roots[7][7];
    for(uint32_t d=0;d<7;d++)for(uint32_t t=0;t<7;t++) {
        roots[d][t]=(uint32_t)tc;
        types[tc++]=(VMSchemaType){SCHEMA_NOMINAL,d,VM_SCHEMA_CLOSED,(uint32_t)ac,d==5?2:1};
        if(d==5)args[ac++]=0; /* First parameter safe, second hidden by recursion. */
        args[ac++]=t;
    }
    VMSchemaInput input={records,7,types,tc,args,ac,fields,10,binders,7};
    VMSchemaStatus status;VMSchemaBudget *schemas=vm_schema_budget_create(SIZE_MAX);assert(schemas);
    VMSchemaOwner *owner=vm_schema_owner_create(schemas,&input,&status);assert(owner&&status==SCHEMA_OK);
    VMSnapshotBudget *snapshots=budget(SIZE_MAX);
    for(uint32_t d=0;d<7;d++)for(uint32_t t=0;t<7;t++) {
        VMSchemaHandle *type=NULL;assert(vm_schema_resolve(owner,roots[d][t],VM_SCHEMA_CLOSED,NULL,0,&type)==SCHEMA_OK);
        bool expected=d==0||d==4||d==6||t<2;
        assert(vm_schema_snapshot_eligible(type)==expected);
        /* Alternating admissible and rejected calls reuse the same workspace. */
        assert(vm_schema_snapshot_eligible(type)==expected);
        if(d==0||d==6) {
            Value *field=d==0?value_data(V_STR,(const uint8_t*)"marker",6):value_sequence(V_ARRAY,NULL,0),*value=NULL,*copy=NULL;assert(field);
            assert(vm_schema_record_create(type,&field,1,&value)==SCHEMA_OK);
            assert(vm_snapshot_create(snapshots,type,value,&copy)==SNAPSHOT_OK);
            assert(copy!=value&&value_equal(value,copy)==VALUE_EQUAL);
            release(value);release(field);release(copy);assert(!vm_snapshot_budget_used(snapshots));
        }
        vm_schema_handle_release(type);
    }
    vm_snapshot_budget_release(snapshots);vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(schemas));vm_schema_budget_release(schemas);
}

static void highest_snapshot_parameter(void)
{
    VMSchemaRecord record={SCHEMA_STANDALONE,"","","eligibility","Last",0,0,1, false};
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,0,2},
        {SCHEMA_PARAMETER,63,0,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,64}};
    uint32_t arguments[66]={0},binder=64;arguments[65]=1;
    VMSchemaField field={"last",2};
    VMSchemaInput input={&record,1,types,4,arguments,66,&field,1,&binder,1};
    VMSchemaBudget *schemas=vm_schema_budget_create(SIZE_MAX);assert(schemas);
    for(size_t stored=0;stored<2;stored++) {
        record.field_count=stored;
        VMSchemaStatus status;VMSchemaOwner *owner=vm_schema_owner_create(schemas,&input,&status);assert(owner);
        VMSchemaHandle *type=NULL;assert(vm_schema_resolve(owner,3,VM_SCHEMA_CLOSED,NULL,0,&type)==SCHEMA_OK);
        assert(vm_schema_snapshot_eligible(type)==!stored);
        vm_schema_handle_release(type);vm_schema_owner_release(owner);assert(!vm_schema_budget_used(schemas));
    }
    vm_schema_budget_release(schemas);
}

static bool capture_authority(const Value *value,void *context)
{ (void)value; (void)context; return false; }
static bool capture_function(const Value *value,void *context,uint32_t *function)
{
    (void)context;
    if(!strcmp(value->as.named.name,"named")) *function=0;
    else if(!strcmp(value->as.named.name,"wrap")) *function=1;
    else return false;
    return true;
}
static void callable_captures(void)
{
    VMSchemaType types[]={{SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CALLABLE,SCHEMA_ASYNC,VM_SCHEMA_CLOSED,0,2}};
    uint32_t arguments[]={0,0},binders[]={0,0},parameters[]={0,1,0};
    VMSchemaInput input={.types=types,.type_count=2,.arguments=arguments,.argument_count=2,.binders=binders,.binder_count=2};
    VMSchemaFunction fn[]={{0,0,0,1,0,SCHEMA_ASYNC},{1,1,1,2,0,SCHEMA_ASYNC}};
    VMSchemaFunctions functions={fn,2,parameters,3};
    VMSchemaBudget *schemas=vm_schema_budget_create(SIZE_MAX);assert(schemas);
    VMSchemaStatus status;VMSchemaOwner *owner=vm_schema_owner_create_with_functions(schemas,&input,&functions,&status);assert(owner);
    VMSchemaHandle *type=NULL;assert(vm_schema_resolve(owner,1,VM_SCHEMA_CLOSED,NULL,0,&type)==SCHEMA_OK);
    VMSchemaCall *call=NULL;assert(vm_schema_call_create(owner,1,NULL,0,&call)==SCHEMA_OK);
    Value *named=NULL,*inner=NULL,*outer=NULL,*copy=NULL;
    assert(vm_schema_callable_create(type,0,"named",&named)==SCHEMA_OK);
    assert(vm_schema_closure_create(type,call,"wrap",&named,1,&inner)==SCHEMA_OK);
    assert(vm_schema_closure_create(type,call,"wrap",&inner,1,&outer)==SCHEMA_OK);
    VMSnapshotBudget *b=budget(65536);
    assert(vm_snapshot_create(b,type,outer,&copy)==SNAPSHOT_INVALID);
    assert(vm_snapshot_create_authorized(b,type,outer,1,capture_authority,NULL,&copy)==SNAPSHOT_INVALID);
    assert(!vm_schema_snapshot_eligible(type)&&!vm_schema_channel_snapshot_eligible(type));
    assert(vm_snapshot_create_capture(b,type,outer,1,capture_authority,capture_function,NULL,&copy)==SNAPSHOT_OK);
    assert(copy!=outer&&copy->as.named.values[0]!=inner&&copy->as.named.values[0]->as.named.values[0]!=named);
    release(copy);copy=NULL;assert(!vm_snapshot_budget_used(b));
    /* A cycle in the physical capture graph must not recurse or leak. */
    outer->as.named.values[0]=outer;
    assert(vm_snapshot_create_capture(b,type,outer,1,capture_authority,capture_function,NULL,&copy)==SNAPSHOT_INVALID);
    outer->as.named.values[0]=inner;assert(!copy&&!vm_snapshot_budget_used(b));
    char *saved_name=named->as.named.name;named->as.named.name="forged";
    assert(vm_snapshot_create_capture(b,type,outer,1,capture_authority,capture_function,NULL,&copy)==SNAPSHOT_INVALID);
    named->as.named.name=saved_name;
    assert(vm_snapshot_budget_value_limits(b,65536,1));
    assert(vm_snapshot_create_capture(b,type,outer,1,capture_authority,capture_function,NULL,&copy)==SNAPSHOT_LIMIT);
    assert(vm_snapshot_reason(b)==SNAPSHOT_REASON_DEPTH&&!copy&&!vm_snapshot_budget_used(b));
    vm_snapshot_budget_release(b);
#ifdef PANACK_TEST_INJECT
    size_t baseline=fault_live(),schema_used=vm_schema_budget_used(schemas),sites=0;
    for(size_t failure=0;!failure||failure<=sites;failure++) {
        fault_reset(failure);b=vm_snapshot_budget_create(65536,32,1024);
        if(b) {
            VMSnapshotStatus result=vm_snapshot_create_capture(b,type,outer,1,capture_authority,capture_function,NULL,&copy);
            if(result==SNAPSHOT_OK) release(copy);
            else assert(result==SNAPSHOT_NO_MEMORY&&fault_triggered()&&!copy);
            copy=NULL;assert(!vm_snapshot_budget_used(b));vm_snapshot_budget_release(b);
        } else assert(fault_triggered());
        if(!failure)sites=fault_attempts();
        fault_reset(0);assert(fault_live()==baseline&&vm_schema_budget_used(schemas)==schema_used);
    }
#endif
    release(outer);release(inner);release(named);vm_schema_call_release(call);vm_schema_handle_release(type);
    vm_schema_owner_release(owner);assert(!vm_schema_budget_used(schemas));vm_schema_budget_release(schemas);
}

static void benchmark(Fixture *f)
{
    Value *items[64];for(size_t i=0;i<64;i++){items[i]=value_size(i);assert(items[i]);}
    Value *source=value_sequence(V_ARRAY,items,64);assert(source);
    VMSnapshotBudget *b=budget(SIZE_MAX);Value *copy=NULL;
    assert(vm_snapshot_create(b,f->types[13],source,&copy)==SNAPSHOT_OK);
    size_t charged=vm_snapshot_budget_used(b);release(copy);
    clock_t start=clock();
    for(size_t i=0;i<1000;i++){assert(vm_snapshot_create(b,f->types[13],source,&copy)==SNAPSHOT_OK);release(copy);}
    double snapshots=(double)(clock()-start)/CLOCKS_PER_SEC;start=clock();
    for(size_t i=0;i<1000;i++){copy=value_sequence(V_ARRAY,items,64);assert(copy);release(copy);}
    double shallow=(double)(clock()-start)/CLOCKS_PER_SEC;
    printf("snapshot benchmark: 1000 x 64 Nat nodes %.6fs; shallow retained-array baseline %.6fs; payload %zu; workspace %zu; ExtendedValue %zu bytes\n",snapshots,shallow,charged,vm_snapshot_budget_workspace(b),sizeof(ExtendedValue));
    release(source);for(size_t i=0;i<64;i++)release(items[i]);vm_snapshot_budget_release(b);
}
int main(int argc, char **argv)
{
    Fixture f=fixture();
    if(argc==2&&!strcmp(argv[1],"--bench")){benchmark(&f);dispose(&f);return 0;}
    assert(argc==1);callable_captures();highest_snapshot_parameter();phantom_and_recursive_eligibility();scalars(&f);sharing(&f);retained_holder_lifetimes(&f);collections(&f);rejection(&f);shared_schema_limit(&f);uniform_nominal_snapshot();typed_queue(&f);
#ifdef PANACK_TEST_INJECT
    allocation_failures(&f);
#endif
    dispose(&f);
#ifdef PANACK_TEST_INJECT
    assert(!fault_live());
#endif
    puts("snapshot contracts: ok");return 0;
}
