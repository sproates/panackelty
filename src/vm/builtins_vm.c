#include "builtins_internal.h"
#include "decode.h"
#include "program.h"
#include "value.h"
#include "verify.h"
#include "vm.h"

#include <stdlib.h>
#include <string.h>

/* Nested bytecode execution shares host context but owns its decoded program. */

Value *builtins_vm_call(VM *vm, const char *name, Value **a)
{
    if (!strcmp(name, "run_bytecode")) {
        REQUIRE(a[0]->kind == V_BYTES, "VM trap: run_bytecode requires Bytes");
        Program nested;
        const char *error = NULL;
        if (!decode(a[0]->as.bytes.data, a[0]->as.bytes.length, &nested, &error) ||
            !verify(&nested, &error)) {
            vm->error = error;
            free_program(&nested);
            return NULL;
        }
        VM child = *vm;
        VMFailure child_failure = {0};
        child.failure = vm->failure ? &child_failure : NULL;
        child.filesystem_stages = NULL;
        child.gzip_streams = NULL;
        child.http_streams = NULL;
        child.digests = NULL;
        child.resource_parent = vm;
        child.crawl_pacing = NULL; child.crawl_registries = NULL; child.crawl_active_registry = NULL; child.crawl_registries_borrowed = false;
        if (!vm->coverage_run) vm_coverage_gap(vm->coverage);
        child.coverage_run = vm_coverage_child(vm->coverage_run, &nested,
            a[0]->as.bytes.data, a[0]->as.bytes.length, "nested\n");
        child.coverage = vm_coverage_run_collector(child.coverage_run);
        child.execution = NULL;
        /* Nested programs own their listeners and must drain them before their
         * decoded functions are released. The blocked parent cannot pump them. */
        child.http_runtime = NULL;
        child.program = &nested;
        child.error = NULL;
        Value *result = execute(&child, program_function(&nested, "main"), NULL);
        if (!vm_coverage_run_close(child.coverage_run)) vm_coverage_gap(vm->coverage);
        if (!result) {
            vm->error = child.error;
            if (vm->failure && child_failure.captured) {
                *vm->failure = child_failure;
                if (vm->failure->nested_depth < SIZE_MAX) vm->failure->nested_depth++;
            }
            free_program(&nested);
            return NULL;
        }
        release(result);
        free_program(&nested);
        return value_void();
    }

    if (!strcmp(name, "run_bytecode_args")) {
        REQUIRE(a[0]->kind == V_BYTES && a[1]->kind == V_ARRAY,
                "VM trap: run_bytecode_args requires Bytes and [Str]");
        Program nested;
        const char *error = NULL;
        if (!decode(a[0]->as.bytes.data, a[0]->as.bytes.length, &nested, &error) ||
            !verify(&nested, &error)) {
            vm->error = error;
            free_program(&nested);
            return NULL;
        }
        char **arguments = calloc(a[1]->as.sequence.count, sizeof(char *));
        if (a[1]->as.sequence.count && !arguments) {
            free_program(&nested);
            return NULL;
        }
        for (size_t i = 0; i < a[1]->as.sequence.count; i++) {
            Value *argument = a[1]->as.sequence.items[i];
            if (argument->kind != V_STR) {
                free(arguments);
                free_program(&nested);
                vm->error = "VM trap: run_bytecode_args requires [Str]";
                return NULL;
            }
            arguments[i] = (char *)argument->as.bytes.data;
        }
        VM child = *vm;
        VMFailure child_failure = {0};
        child.failure = vm->failure ? &child_failure : NULL;
        child.filesystem_stages = NULL;
        child.gzip_streams = NULL;
        child.http_streams = NULL;
        child.digests = NULL;
        child.resource_parent = vm;
        child.crawl_pacing = NULL; child.crawl_registries = NULL; child.crawl_active_registry = NULL; child.crawl_registries_borrowed = false;
        if (!vm->coverage_run) vm_coverage_gap(vm->coverage);
        child.coverage_run = vm_coverage_child(vm->coverage_run, &nested,
            a[0]->as.bytes.data, a[0]->as.bytes.length, "nested\n");
        child.coverage = vm_coverage_run_collector(child.coverage_run);
        child.execution = NULL;
        /* Nested programs own their listeners and must drain them before their
         * decoded functions are released. The blocked parent cannot pump them. */
        child.http_runtime = NULL;
        child.program = &nested;
        child.argc = (int)a[1]->as.sequence.count;
        child.argv = arguments;
        child.error = NULL;
        Value *result = execute(&child, program_function(&nested, "main"), NULL);
        free(arguments);
        if (!vm_coverage_run_close(child.coverage_run)) vm_coverage_gap(vm->coverage);
        if (!result) {
            vm->error = child.error;
            if (vm->failure && child_failure.captured) {
                *vm->failure = child_failure;
                if (vm->failure->nested_depth < SIZE_MAX) vm->failure->nested_depth++;
            }
            free_program(&nested);
            return NULL;
        }
        release(result);
        free_program(&nested);
        return value_void();
    }
    vm->error = "VM trap: unknown builtin";
    return NULL;
}
