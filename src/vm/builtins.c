#include "http_transport.h"
#include "builtins.h"
#include "console_write.h"
#include "console_read.h"

#include "builtins_internal.h"
#include "host.h"
#include "host_capabilities.h"
#include "filesystem_stage.h"
#include "gzip_stream.h"
#include "digest.h"
#include "host_types.h"

#include <stdlib.h>
#include <string.h>

/* One registry supplies arity, purity, and implementation selection. */

static Value *function_reference(VM *vm, const char *name, Value **arguments)
{
    (void)name;
    Value *target = arguments[0];
    if (target->kind != V_STR || memchr(target->as.bytes.data, 0, target->as.bytes.length)) {
        vm->error = "VM trap: invalid function reference";
        return NULL;
    }
    const char *symbol = (const char *)target->as.bytes.data;
    if (!program_function(vm->program, symbol) || builtin(symbol)) {
        vm->error = "VM trap: function reference target was not found";
        return NULL;
    }
    CaptureCheck status;
    Value *result = value_closure(symbol, NULL, 0, &status);
    if (!result) vm->error = "native VM out of memory";
    return result;
}

static Value *closure_create(VM *vm, const char *name, Value **arguments)
{
    (void)name;
    Value *target = arguments[0], *environment = arguments[1];
    size_t arity;
    bool reference = target->kind == V_CLOSURE && target->as.named.count == 0;
    bool legacy = target->kind == V_STR &&
        !memchr(target->as.bytes.data, 0, target->as.bytes.length);
    if ((!reference && !legacy) || environment->kind != V_ARRAY ||
        arguments[2]->kind != V_NAT || !value_index(arguments[2], &arity)) {
        vm->error = "VM trap: invalid closure construction";
        return NULL;
    }
    char *symbol = copy_text(reference ? target->as.named.name : (const char *)target->as.bytes.data);
    if (!symbol) { vm->error = "native VM out of memory"; return NULL; }
    Function *function = program_function(vm->program, symbol);
    size_t count = environment->as.sequence.count;
    if (!function || builtin(symbol)) {
        vm->error = "VM trap: closure target was not found";
    } else if (count > function->param_count || arity != function->param_count - count) {
        vm->error = "VM trap: closure capture layout does not match target arity";
    }
    Value *result = NULL;
    if (!vm->error) {
        CaptureCheck status;
        result = value_closure(symbol, environment->as.sequence.items, count, &status);
        if (!result) vm->error = status == CAPTURE_OUT_OF_MEMORY
            ? "native VM out of memory" : "VM trap: closure cannot capture a resource-bearing value";
    }
    free(symbol);
    return result;
}

static Value *async_service_only(VM *vm, const char *name, Value **arguments)
{
    (void)name;
    (void)arguments;
    vm->error = "VM trap: async service requires await";
    return NULL;
}

bool builtin_is_async(const Builtin *entry)
{
    return entry && entry->call == async_service_only;
}

bool builtin_is_local_state(const Builtin *entry)
{
    return entry && (entry->dispatch == BUILTIN_SCOPED || entry->call == builtins_http_state_call ||
                     entry->call == builtins_http_writer_call ||
                     entry->call == builtins_http_connection_call);
}

static Value *state_execution_only(VM *vm, const char *name, Value **arguments)
{
    (void)name;
    (void)arguments;
    vm->error = "VM trap: State operation requires an execution";
    return NULL;
}

static Value *scoped_execution_only(VM *vm, const char *name, Value **arguments)
{
    (void)name; (void)arguments;
    vm->error = "VM trap: scoped operation requires an owner boundary";
    return NULL;
}

static const Builtin BUILTINS[] = {
#include "native_registry.inc"
};

const Builtin *builtin(const char *name)
{
    for (size_t i = 0; i < sizeof(BUILTINS) / sizeof(*BUILTINS); i++) {
        if (!strcmp(name, BUILTINS[i].name)) {
            return &BUILTINS[i];
        }
    }
    return NULL;
}

Value *builtin_call(VM *vm, const char *name, Value **arguments)
{
    const Builtin *entry = builtin(name);
    if (!entry) {
        vm->error = "VM trap: unknown builtin";
        return NULL;
    }
    if(vm->program&&vm->program->verified_typed)for(size_t i=0;i<entry->arity;i++)
        if(!arguments||!arguments[i]||arguments[i]->kind==V_VOID){vm->error="VM trap: Void is not a native argument";return NULL;}
    return entry->call(vm, name, arguments);
}
