#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "schema.h"
#include "render.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    /* An incomplete typed marker must not fall through to legacy native entry. */
    Instruction plain_code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}}, {.op = OP_RETURN}};
    Function plain_main = {.name = "main", .ins = plain_code, .ins_count = 2};
    Program incomplete = {.functions = &plain_main, .count = 1, .typed_version = 10};
    const char *entry_error = NULL;
    assert(!verify(&incomplete, &entry_error));
    VM incomplete_vm = {.program = &incomplete};
    VMCoverage *coverage = vm_coverage_create(&incomplete, 2, UINT64_MAX); assert(coverage);
    incomplete_vm.coverage = coverage;
    assert(!execute(&incomplete_vm, &plain_main, NULL) && incomplete_vm.error);
    incomplete_vm.error = NULL;
    assert(!vm_execution_create(&incomplete_vm, &plain_main, NULL, NULL, NULL, &entry_error));
    assert(!vm_coverage_entries(coverage, 0) && !vm_coverage_cell(coverage, 0, 0)->attempted);
    incomplete_vm.coverage = NULL; vm_coverage_destroy(coverage);
    incomplete.typed_version = 0; incomplete.verified_typed = true; incomplete_vm.error = NULL;
    assert(!execute(&incomplete_vm, &plain_main, NULL) && incomplete_vm.error);
    /* Native execution APIs also refuse typed opcodes in an ordinary program. */
    incomplete.verified_typed = false; incomplete_vm.error = NULL;
    Instruction raw_call[] = {{.op = OP_TYPED_CALL, .name = "print", .arity = 0}, {.op = OP_RETURN}};
    plain_main.ins = raw_call;
    assert(!execute(&incomplete_vm, &plain_main, NULL));
    assert(incomplete_vm.error && strstr(incomplete_vm.error, "typed call environment"));
    assert(argc == 2);
    FILE *file = fopen(argv[1], "rb"); assert(file);
    assert(!fseek(file, 0, SEEK_END)); long size = ftell(file); assert(size > 0 && size < MAX_ARTIFACT);
    rewind(file); uint8_t *bytes = malloc((size_t)size); assert(bytes);
    assert(fread(bytes, 1, (size_t)size, file) == (size_t)size); fclose(file);
    Program program = {0}; const char *error = NULL;
    assert(decode(bytes, (size_t)size, &program, &error));
    assert(verify(&program, &error) && program.verified_typed);
    program.verified_typed = false;
    VM denied = {.program = &program};
    assert(!execute(&denied, program_function(&program, "main"), NULL) && denied.error);
    assert(verify(&program, &error));
    VM vm = {.program = &program};
    Value *value = execute(&vm, program_function(&program, "main"), NULL);
    if (vm.error) fprintf(stderr, "%s\n", vm.error);
    assert(value && value->kind == V_RECORD && value->schema_type && value->as.named.count == 1);
    Value *inner = value->as.named.values[0];
    assert(inner->kind == V_RECORD && inner->schema_type);
    Value *text = inner->as.named.values[0];
    assert(text->kind == V_STR && text->as.bytes.length == 5 && !memcmp(text->as.bytes.data, "hello", 5));
    Function *generic = program_function(&program, "factory");
    if (generic) {
        /* Source values cannot substitute for the internal generic environment. */
        assert(!execute(&vm, generic, &text));
        assert(vm.error && strstr(vm.error, "typed call environment")); vm.error = NULL;
        VMSchemaHandle *wrong = NULL; bool equal = true;
        size_t expression = 0;
        for (;; expression++) {
            const VMSchemaType *candidate = vm_schema_type(program.schema_owner, expression); assert(candidate);
            uint32_t argument;
            if (candidate->kind != SCHEMA_NOMINAL || candidate->target != vm_schema_handle_target(inner->schema_type) ||
                candidate->argument_count != 1 || !vm_schema_argument(program.schema_owner, candidate->argument_start, &argument)) continue;
            const VMSchemaType *child = vm_schema_type(program.schema_owner, argument);
            if (child && child->kind == SCHEMA_CORE && child->target == SCHEMA_NAT) break;
        }
        assert(vm_schema_resolve(program.schema_owner, (uint32_t)expression, VM_SCHEMA_CLOSED, NULL, 0, &wrong) == SCHEMA_OK);
        assert(vm_schema_handle_equal(inner->schema_type, wrong, &equal) == SCHEMA_OK && !equal);
        vm_schema_handle_release(wrong);
    }
    Value *pass = execute(&vm, program_function(&program, "pass"), &value);
    assert(pass == value); release(pass);
    Value *read = execute(&vm, program_function(&program, "read"), &value);
    assert(read == text); release(read);
    VMExecution *run = vm_execution_create(&vm, program_function(&program, "main"), NULL, NULL, NULL, &error);
    assert(run);
    VMExecutionStatus state;
    size_t steps = 0;
    do { state = vm_execution_advance(run, 1); assert(++steps < 1000); } while (state == VM_YIELDED);
    assert(state == VM_COMPLETED && value_equal(value, vm_execution_result(run)) == VALUE_EQUAL);
    assert(vm_execution_destroy(run));
    for (size_t budget = 1; budget < steps; budget++) {
        run = vm_execution_create(&vm, program_function(&program, "main"), NULL, NULL, NULL, &error);
        assert(run && vm_execution_advance(run, budget) == VM_YIELDED);
        assert(vm_execution_destroy(run)); /* Drop live generic frames at every yield point. */
    }
    /* Same spelling and data cannot forge nominal identity. */
    Value *raw = named_value(V_RECORD, value->as.named.name, value->as.named.names, value->as.named.values, 1);
    assert(raw);
    assert(value_equal(raw, value) == VALUE_EQUAL);
    Buffer typed_text = {0}, raw_text = {0};
    assert(render(&typed_text, value, false) && render(&raw_text, raw, false));
    assert(typed_text.length == raw_text.length && !memcmp(typed_text.data, raw_text.data, typed_text.length));
    free(typed_text.data); free(raw_text.data);
    assert(!execute(&vm, program_function(&program, "pass"), &raw));
    assert(vm.error && strstr(vm.error, "typed argument mismatch")); release(raw); vm.error = NULL;
    /* Separately loaded identical bytes form a different universe. */
    Program other = {0}; assert(decode(bytes, (size_t)size, &other, &error) && verify(&other, &error));
    VM second = {.program = &other};
    Value *foreign = execute(&second, program_function(&other, "main"), NULL);
    assert(foreign && value_equal(value, foreign) == VALUE_EQUAL); release(foreign);
    assert(!execute(&second, program_function(&other, "pass"), &value));
    assert(second.error && strstr(second.error, "typed argument mismatch"));
    free_program(&other);
    assert(value_equal(value, value) == VALUE_EQUAL);
    retain(inner); free_program(&program); release(value);
    assert(inner->schema_type && !strcmp(vm_schema_record(vm_schema_handle_owner(inner->schema_type),
        vm_schema_handle_target(inner->schema_type))->name, "Message"));
    release(inner);
    /* Every truncated envelope fails without publishing a partial owner. */
    for (size_t n = 0; n < (size_t)size; n++) {
        assert(!decode(bytes, n, &program, &error)); free_program(&program);
    }
    free(bytes);
    puts("typed saved execution: checked construction, passage, extraction, identity and lifetime passed");
    return 0;
}
