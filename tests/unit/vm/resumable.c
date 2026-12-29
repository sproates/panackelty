/* Internal host-driven execution contracts; no OS event loop is required. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "buffer.h"
#include "decode.h"
#include "render.h"
#include "verify.h"
#include "vm.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void expect_nat(Value *value, size_t expected)
{
    size_t actual;
    assert(value && value->kind == V_NAT && value_index(value, &actual) && actual == expected);
}

static void result_and_argument_lifetimes(void)
{
    char *params[] = {"value"};
    Instruction code[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .params = params, .param_count = 1,
                   .ins = code, .ins_count = 2};
    Program program = {.functions = &fn, .count = 1};
    VM vm = {.program = &program};
    Value *argument = value_size(17);
    const char *error;
    VMExecution *run = vm_execution_create(&vm, &fn, &argument, NULL, NULL, &error);
    assert(run && !error && argument->refs == 2);
    assert(vm_execution_advance(run, 0) == VM_YIELDED && argument->refs == 2);
    assert(vm_execution_advance(run, 1) == VM_YIELDED && argument->refs == 3);
    assert(!vm_execution_result(run));
    assert(!vm_execution_create(&vm, &fn, &argument, NULL, NULL, &error) && error);
    assert(!vm.error); /* A rejected second start must not poison the first. */
    assert(vm_execution_advance(run, 1) == VM_COMPLETED && argument->refs == 2);
    assert(vm_execution_advance(run, 0) == VM_COMPLETED);
    assert(vm_execution_advance(run, 10) == VM_COMPLETED);
    assert(vm_execution_result(run) == argument);
    assert(vm_execution_destroy(run) && !vm.execution && argument->refs == 1);
    for (size_t budget = 0; budget <= 1; budget++) {
        run = vm_execution_create(&vm, &fn, &argument, NULL, NULL, &error);
        assert(run && vm_execution_advance(run, budget) == VM_YIELDED);
        assert(vm_execution_destroy(run) && argument->refs == 1);
    }
    /* Trap releases all frame references, and a fresh invocation resets error. */
    code[1].op = OP_MATCH_FAIL;
    run = vm_execution_create(&vm, &fn, &argument, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 1) == VM_YIELDED);
    assert(vm_execution_advance(run, 1) == VM_TRAPPED && vm.error);
    assert(argument->refs == 1 && !vm_execution_result(run));
    assert(vm_execution_advance(run, 1) == VM_TRAPPED);
    assert(vm_execution_destroy(run));
    code[1].op = OP_RETURN;
    run = vm_execution_create(&vm, &fn, &argument, NULL, NULL, &error);
    assert(run && !vm.error && vm_execution_advance(run, 2) == VM_COMPLETED);
    assert(vm_execution_destroy(run));
    release(argument);
}

static void direct_indirect_calls_and_interleaved_sessions(void)
{
    char *params[] = {"value"};
    Instruction identity[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
    Instruction outer[] = {
        {.op = OP_CONST, .constant = {.tag = 3, .text = "identity", .text_length = 8}},
        {.op = OP_LOAD, .name = "value"},
        {.op = OP_CALL, .name = "identity", .arity = 1},
        {.op = OP_CALL_VALUE, .arity = 1},
        {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "identity", .params = params, .param_count = 1, .ins = identity, .ins_count = 2},
        {.name = "main", .params = params, .param_count = 1, .ins = outer, .ins_count = 5}};
    Program program = {.functions = functions, .count = 2};
    for (size_t budget = 1; budget <= 11; budget++) {
        VM first = {.program = &program}, second = {.program = &program};
        Value *a = value_size(11), *b = value_size(29);
        const char *error;
        VMExecution *one = vm_execution_create(&first, &functions[1], &a, NULL, NULL, &error);
        VMExecution *two = vm_execution_create(&second, &functions[1], &b, NULL, NULL, &error);
        assert(one && two);
        VMExecutionStatus left = VM_YIELDED, right = VM_YIELDED;
        size_t turns = 0;
        while (left == VM_YIELDED || right == VM_YIELDED) {
            assert(++turns <= 9);
            left = vm_execution_advance(one, budget);
            right = vm_execution_advance(two, 1);
        }
        assert(left == VM_COMPLETED && right == VM_COMPLETED && turns == 9);
        expect_nat(vm_execution_result(one), 11);
        expect_nat(vm_execution_result(two), 29);
        assert(vm_execution_destroy(one) && vm_execution_destroy(two));
        assert(a->refs == 1 && b->refs == 1);
        release(a);
        release(b);
    }
}

static void iterators_survive_yields(void)
{
    char *params[] = {"items"};
    Instruction code[] = {
        {.op = OP_LOAD, .name = "items"},
        {.op = OP_ITER_INIT, .name = "cursor"},
        {.op = OP_ITER_NEXT, .name = "cursor", .name2 = "item", .target = 6},
        {.op = OP_LOAD, .name = "item"},
        {.op = OP_STORE, .name = "last"},
        {.op = OP_JUMP, .target = 2},
        {.op = OP_LOAD, .name = "last"}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .params = params, .param_count = 1,
                   .ins = code, .ins_count = 8};
    Program program = {.functions = &fn, .count = 1};
    Value *first = value_size(3), *last = value_size(8);
    Value *items[] = {first, last};
    Value *array = value_sequence(V_ARRAY, items, 2);
    uint8_t bytes[] = {3, 8};
    Value *byte_values = value_data(V_BYTES, bytes, sizeof(bytes));
    Value *range = value_new(V_RANGE);
    assert(range && pn_big_from_digits(&range->as.range.start, "3", 1, 1));
    assert(pn_big_from_digits(&range->as.range.end, "9", 1, 1));
    Value *iterables[] = {array, byte_values, range};
    for (size_t i = 0; i < 3; i++) {
        VM vm = {.program = &program};
        const char *error;
        VMExecution *run = vm_execution_create(&vm, &fn, &iterables[i], NULL, NULL, &error);
        assert(run);
        size_t steps = 0, expected = i == 2 ? 29 : 13;
        VMExecutionStatus status;
        do {
            status = vm_execution_advance(run, 1);
            assert(++steps <= expected);
        } while (status == VM_YIELDED);
        assert(status == VM_COMPLETED && steps == expected);
        expect_nat(vm_execution_result(run), 8);
        assert(vm_execution_destroy(run) && iterables[i]->refs == 1);
        run = vm_execution_create(&vm, &fn, &iterables[i], NULL, NULL, &error);
        assert(run && vm_execution_advance(run, 3) == VM_YIELDED);
        assert(vm_execution_destroy(run) && iterables[i]->refs == 1);
        release(iterables[i]);
    }
    assert(first->refs == 1 && last->refs == 1);
    release(first);
    release(last);
}

static void deep_calls_and_suspended_cleanup(void)
{
    /* A long call chain forces frame-array growth without native recursion. */
    enum { DEPTH = 300 };
    Function functions[DEPTH];
    Instruction code[DEPTH][3];
    char names[DEPTH][16];
    char *params[] = {"value"};
    for (size_t i = 0; i < DEPTH; i++) {
        snprintf(names[i], sizeof(names[i]), "fn%zu", i);
        code[i][0] = (Instruction){.op = OP_LOAD, .name = "value"};
        code[i][1] = (Instruction){.op = OP_CALL, .name = names[i + (i + 1 < DEPTH)], .arity = 1};
        code[i][2] = (Instruction){.op = OP_RETURN};
        functions[i] = (Function){.name = names[i], .params = params, .param_count = 1,
                                  .ins = code[i], .ins_count = 3};
    }
    code[DEPTH - 1][1].op = OP_RETURN;
    Program program = {.functions = functions, .count = DEPTH};
    Value *value = value_size(42);
    for (size_t stop = 0; stop < 2; stop++) {
        VM vm = {.program = &program};
        const char *error;
        VMExecution *run = vm_execution_create(&vm, functions, &value, NULL, NULL, &error);
        assert(run && vm_execution_advance(run, 2 * (DEPTH - 1)) == VM_YIELDED);
        assert(value->refs == DEPTH + 1);
        if (!stop) {
            assert(vm_execution_advance(run, DEPTH + 1) == VM_COMPLETED);
            expect_nat(vm_execution_result(run), 42);
        }
        assert(vm_execution_destroy(run) && value->refs == 1);
    }
    release(value);
}

typedef struct {
    VM *vm;
    Function *function;
    VMExecution *execution;
    size_t calls;
    bool fail;
} FakeHost;

static Value *fake_host(void *context, const char *name, Value **arguments,
                       size_t arity, const char **error)
{
    FakeHost *host = context;
    assert(!strcmp(name, "print") && arity == 1);
    expect_nat(arguments[0], 23);
    host->calls++;
    assert(vm_execution_advance(host->execution, 1) == VM_BUSY);
    assert(!vm_execution_destroy(host->execution));
    const char *busy;
    assert(!vm_execution_create(host->vm, host->function, arguments, NULL, NULL, &busy));
    assert(busy && !host->vm->error);
    assert(!execute(host->vm, host->function, arguments) && !host->vm->error);
    if (host->fail) {
        *error = "fake host failed";
        return NULL;
    }
    return value_void();
}

static void host_policy_and_exit(void)
{
    char *params[] = {"value"};
    Instruction code[] = {{.op = OP_LOAD, .name = "value"},
                           {.op = OP_CALL, .name = "print", .arity = 1}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .params = params, .param_count = 1,
                   .ins = code, .ins_count = 3};
    Program program = {.functions = &fn, .count = 1};
    Value *value = value_size(23);
    VM vm = {.program = &program};
    const char *error;
    FakeHost host = {.vm = &vm, .function = &fn};
    for (size_t failure = 0; failure < 2; failure++) {
        host.fail = failure != 0;
        host.execution = vm_execution_create(&vm, &fn, &value, fake_host, &host, &error);
        assert(host.execution && vm_execution_advance(host.execution, 1) == VM_YIELDED);
        assert(vm_execution_advance(host.execution, 1) == (failure ? VM_TRAPPED : VM_YIELDED));
        if (!failure) {
            assert(vm_execution_advance(host.execution, 1) == VM_COMPLETED);
        } else {
            assert(!strcmp(vm.error, "fake host failed"));
        }
        assert(vm_execution_destroy(host.execution) && value->refs == 1);
    }
    assert(host.calls == 2);
    /* Never call native exit, even with a host adapter configured. */
    code[1].name = "process_exit";
    VMExecution *run = vm_execution_create(&vm, &fn, &value, fake_host, &host, &error);
    assert(run && vm_execution_advance(run, 2) == VM_EXITED);
    assert(vm_execution_exit_status(run) == 23 && !vm.error && !vm_execution_result(run));
    assert(vm_execution_advance(run, 99) == VM_EXITED && host.calls == 2);
    assert(vm_execution_destroy(run) && value->refs == 1);
    code[1].name = "read_file";
    run = vm_execution_create(&vm, &fn, &value, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 2) == VM_TRAPPED);
    assert(strstr(vm.error, "host service is unavailable"));
    assert(vm_execution_destroy(run));
    /* Reject before decoding, even when an adapter would accept the service. */
    code[1].name = "run_bytecode";
    run = vm_execution_create(&vm, &fn, &value, fake_host, &host, &error);
    assert(run && vm_execution_advance(run, 2) == VM_TRAPPED && host.calls == 2);
    assert(strstr(vm.error, "nested execution is unavailable"));
    assert(vm_execution_destroy(run));
    release(value);
}

/* Classification is data, not a match on diagnostic text. No caller here catches
 * a trap: existing standalone execution still terminates on every failure. */
static void request_fault_categories(void)
{
    char *params[] = {"left", "right"};
    Instruction code[] = {{.op = OP_LOAD, .name = "left"},
                          {.op = OP_LOAD, .name = "right"},
                          {.op = OP_BINARY, .code = 3}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .params = params, .param_count = 2,
                   .ins = code, .ins_count = 4};
    Program program = {.functions = &fn, .count = 1};
    VM vm = {.program = &program};
    Value *arguments[] = {value_size(7), value_size(0)};
    const char *error = NULL;
    VMExecution *run = vm_execution_create(&vm, &fn, arguments, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 8) == VM_TRAPPED);
    assert(vm.error && vm.fault_kind == VM_FAULT_REQUEST);
    assert(vm_execution_destroy(run));
    assert(arguments[0]->refs == 1 && arguments[1]->refs == 1);

    /* Nat underflow is also a checked domain error. */
    code[2].code = 1;
    Value *reversed[] = {arguments[1], arguments[0]};
    run = vm_execution_create(&vm, &fn, reversed, NULL, NULL, &error);
    assert(run && vm.fault_kind == VM_FAULT_FATAL);
    assert(vm_execution_advance(run, 8) == VM_TRAPPED);
    assert(vm.fault_kind == VM_FAULT_REQUEST && vm_execution_destroy(run));

    /* Bad operand types remain fatal even immediately after a recoverable fault. */
    Value *invalid = value_bool(true);
    Value *bad[] = {invalid, arguments[0]};
    run = vm_execution_create(&vm, &fn, bad, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 8) == VM_TRAPPED);
    assert(vm.fault_kind == VM_FAULT_FATAL && vm_execution_destroy(run));
    release(invalid);

    code[2].op = OP_INDEX_GET;
    Value *array = value_sequence(V_ARRAY, NULL, 0);
    Value *indexing[] = {array, arguments[1]};
    run = vm_execution_create(&vm, &fn, indexing, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 8) == VM_TRAPPED);
    assert(vm.fault_kind == VM_FAULT_REQUEST && vm_execution_destroy(run));
    assert(array->refs == 1);
    release(array);
    release(arguments[0]);
    release(arguments[1]);
}

static Value *dispatch_host(void *context, const char *name, Value **arguments,
                            size_t arity, const char **error)
{
    (void)arguments;
    (void)error;
    assert(!strcmp(name, "command_args") && arity == 0);
    (*(size_t *)context)++;
    return value_sequence(V_ARRAY, NULL, 0);
}

static void ordinary_builtin_dispatch_preserves_host_boundary(void)
{
    /* Both prepared and fallback paths must keep pure work inside the VM,
     * while forwarding ordinary effectful work to the configured host. */
    for (size_t prepared = 0; prepared < 2; prepared++) {
        for (size_t indirect = 0; indirect < 2; indirect++) {
            for (size_t effectful = 0; effectful < 2; effectful++) {
                const char *name = effectful ? "command_args" : "len";
                Instruction code[4] = {0};
                size_t used = 0, calls = 0;
                if (indirect) code[used++] = (Instruction){.op = OP_CONST,
                    .constant = {.tag = 3, .text = (char *)name, .text_length = strlen(name)}};
                if (!effectful) code[used++] = (Instruction){.op = OP_CONST,
                    .constant = {.tag = 3, .text = "abc", .text_length = 3}};
                code[used++] = (Instruction){.op = indirect ? OP_CALL_VALUE : OP_CALL,
                    .name = (char *)name, .arity = effectful ? 0 : 1};
                code[used++] = (Instruction){.op = OP_RETURN};
                Function fn = {.name = "main", .ins = code, .ins_count = used};
                Program program = {.functions = &fn, .count = 1};
                const char *error = NULL;
                if (prepared) assert(verify(&program, &error));
                VM vm = {.program = &program};
                VMExecution *run = vm_execution_create(&vm, &fn, NULL, dispatch_host, &calls, &error);
                assert(run && !error && vm_execution_advance(run, 20) == VM_COMPLETED);
                Value *result = vm_execution_result(run);
                assert(!vm.error && calls == effectful);
                if (effectful) assert(result && result->kind == V_ARRAY && result->as.sequence.count == 0);
                else expect_nat(result, 3);
                assert(vm_execution_destroy(run));
            }
        }
    }
}

static void empty_array_literals(void)
{
    Instruction code[] = {
        {.op = OP_MAKE_ARRAY}, {.op = OP_ITER_INIT, .name = "cursor"},
        {.op = OP_ITER_NEXT, .name = "cursor", .name2 = "item", .target = 4},
        {.op = OP_MATCH_FAIL},
        {.op = OP_MAKE_ARRAY}, {.op = OP_MAKE_ARRAY},
        {.op = OP_MAKE_ARRAY, .count = 2}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .ins = code, .ins_count = 8};
    Program program = {.functions = &fn, .count = 1};
    VM vm = {.program = &program};
    Value *pair = execute(&vm, &fn, NULL);
    assert(pair && !vm.error && pair->kind == V_ARRAY && pair->as.sequence.count == 2);
    Value *left = pair->as.sequence.items[0], *right = pair->as.sequence.items[1];
    assert(left != right && value_equal(left, right) == VALUE_EQUAL);
    for (size_t i = 0; i < 2; i++) {
        Value *empty = pair->as.sequence.items[i];
        assert(empty->kind == V_ARRAY && empty->refs == 1 && !empty->as.sequence.count);
        assert(!empty->as.sequence.items && !empty->as.sequence.storage);
    }
    Value *one = value_array_append(left, right);
    assert(one && one->as.sequence.count == 1 && one->as.sequence.items[0] == right);
    Value *prefix = value_array_concat(left, one), *suffix = value_array_concat(one, right);
    release(pair);
    assert(prefix && suffix && value_equal(prefix, one) == VALUE_EQUAL);
    assert(value_equal(suffix, one) == VALUE_EQUAL);
    release(prefix);
    release(suffix);
    release(one);
}

static void literal_cache_lifetime_and_identity(void)
{
    char text[] = {'h', (char)0xc3, (char)0xa9, 0, 'x'};
    for (size_t kind = 0; kind < 6; kind++) {
        Constant literal = {.tag = kind < 3 ? (uint8_t)kind : 3};
        if (kind < 3) {
            assert(pn_big_from_digits(&literal.number, kind == 2 ? "0" : "123", kind == 2 ? 1 : 3, 1));
            literal.exponent = -2;
            literal.boolean = kind == 2; /* Decimal negative zero. */
        } else {
            literal.text = kind == 3 ? text : kind == 4 ? "" : "replacement";
            literal.text_length = kind == 3 ? sizeof(text) : strlen(literal.text);
        }
        Instruction main_code[] = {{.op = OP_CALL, .name = "z", .arity = 0},
            {.op = OP_CALL, .name = "z", .arity = 0}, {.op = OP_MAKE_ARRAY, .count = 2}, {.op = OP_RETURN}};
        Instruction literal_code[] = {{.op = OP_CONST, .constant = literal}, {.op = OP_RETURN}};
        Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 4},
            {.name = "z", .ins = literal_code, .ins_count = 2}};
        Program program = {.functions = functions, .count = 2};
        VM vm = {.program = &program};
        Value *uncached = execute(&vm, &functions[0], NULL);
        assert(uncached && !vm.error && uncached->as.sequence.items[0] != uncached->as.sequence.items[1]);
        const char *error = NULL;
        assert(verify(&program, &error) && program.resolved_constants && program.constant_count == 1);
        Value *cached = execute(&vm, &functions[0], NULL);
        assert(cached && !vm.error && value_equal(cached, uncached));
        Value *item = cached->as.sequence.items[0];
        assert(item == cached->as.sequence.items[1] && item->refs == 2);
        if (kind == 2) assert(item->as.decimal.negative_zero && item->as.decimal.exponent == -2);
        Value *second = execute(&vm, &functions[0], NULL);
        assert(second && value_equal(second, cached) && second->as.sequence.items[0] != item);
        release(second);
        for (size_t budget = 1; budget <= 4; budget++) {
            VMExecution *run = vm_execution_create(&vm, &functions[0], NULL, NULL, NULL, &error);
            assert(run && !error && vm_execution_advance(run, budget) == VM_YIELDED);
            assert(vm_execution_destroy(run));
        }
        /* A subsequent verification must replace slot metadata, including on failure. */
        literal_code[0].constant = (Constant){.tag = 3, .text = "new", .text_length = 3};
        assert(verify(&program, &error));
        Value *changed = execute(&vm, &functions[0], NULL);
        assert(changed && changed->as.sequence.items[0]->kind == V_STR);
        assert(changed->as.sequence.items[0]->as.bytes.length == 3);
        release(changed);
        main_code[3].op = OP_POP;
        assert(!verify(&program, &error) && !program.resolved_constants);
        release(cached);
        release(uncached);
        pn_big_free(&literal.number);
    }
}

static bool failure_wait(void *context, Value *value, const char **error)
{
    (void)context; (void)value; (void)error;
    return true;
}

void failure_capture_contracts(void)
{
    enum { DEPTH = 40 };
    Function functions[DEPTH];
    Instruction code[DEPTH][3];
    char names[DEPTH][16];
    for (size_t i = 0; i < DEPTH; i++) {
        snprintf(names[i], sizeof(names[i]), "failure%zu", i);
        code[i][0] = (Instruction){.op = OP_CONST, .constant = {.tag = 5}};
        code[i][1] = (Instruction){.op = OP_CALL, .name = names[i + (i + 1 < DEPTH)]};
        code[i][2] = (Instruction){.op = OP_RETURN};
        functions[i] = (Function){.name = names[i], .ins = code[i], .ins_count = 3};
    }
    code[DEPTH - 1][1].op = OP_MATCH_FAIL;
    Program program = {.functions = functions, .count = DEPTH};
    VMFailure failure = {0};
    VM vm = {.program = &program, .failure = &failure};
    const char *error = NULL;
    VMExecution *run = vm_execution_create(&vm, functions, NULL, NULL, NULL, &error);
    assert(run && !failure.captured);
    assert(vm_execution_advance(run, 0) == VM_YIELDED && !failure.captured);
    assert(vm_execution_advance(run, 1000) == VM_TRAPPED);
    assert(failure.captured && failure.count == VM_FAILURE_FRAMES && failure.truncated);
    assert(failure.origin_available);
    assert(!failure.nested_depth);
    for (size_t i = 0; i < failure.count; i++) {
        assert(failure.frames[i].function == DEPTH - 1 - i);
        assert(failure.frames[i].instruction == 1);
    }
    VMFailure saved = failure;
    assert(!vm_execution_create(&vm, functions, NULL, NULL, NULL, &error));
    assert(!memcmp(&saved, &failure, sizeof(saved)));
    assert(vm_execution_advance(run, 1) == VM_TRAPPED);
    assert(vm_execution_destroy(run));
    assert(!memcmp(&saved, &failure, sizeof(saved)));

    /* A new successful invocation clears stale state, including truncation. */
    code[0][1].op = OP_RETURN;
    run = vm_execution_create(&vm, functions, NULL, NULL, NULL, &error);
    assert(run && !failure.captured && !failure.count && !failure.truncated);
    assert(vm_execution_advance(run, 10) == VM_COMPLETED);
    assert(vm_execution_destroy(run) && !failure.captured);

    /* Partially installed callees attribute failure to the caller's CALL. */
    code[0][1] = (Instruction){.op = OP_CALL, .name = names[1]};
    functions[1].param_count = 1;
    vm.error = NULL;
    assert(!execute(&vm, functions, NULL));
    assert(failure.captured && failure.count == 1);
    assert(failure.frames[0].function == 0 && failure.frames[0].instruction == 1);
    functions[1].param_count = 0;
    vm.error = NULL;
    assert(!execute(&vm, NULL, NULL));
    assert(failure.captured && failure.count == 0 && !failure.origin_available);

    /* Invalid embedding fixtures must not invent a location beyond the body. */
    functions[1].ins_count = 0;
    vm.error = NULL;
    assert(!execute(&vm, functions, NULL));
    assert(failure.captured && !failure.origin_available && failure.count == 1);
    assert(failure.frames[0].function == 0 && failure.frames[0].instruction == 1);
    functions[1].ins_count = 3;

    /* A suspended native completion retains the original instruction, not the
     * following RETURN. A successful completion may subsequently trap there. */
    code[0][0] = (Instruction){.op = OP_CONST, .constant = {.tag = 5}};
    code[0][1] = (Instruction){.op = OP_CALL, .name = "print", .arity = 1};
    code[0][2].op = OP_MATCH_FAIL;
    for (size_t mode = 0; mode < 2; mode++) {
        run = vm_execution_create_pending(&vm, functions, NULL, failure_wait, NULL, &error);
        assert(run && vm_execution_advance(run, 10) == VM_WAITING && !failure.captured);
        assert(vm_execution_complete_print(run, mode ? NULL : "completion failed"));
        if (mode) assert(vm_execution_advance(run, 10) == VM_TRAPPED);
        else assert(!strcmp(vm.error, "completion failed"));
        assert(failure.captured && failure.count == 1);
        assert(failure.frames[0].instruction == (mode ? 2 : 1));
        assert(vm_execution_destroy(run));
    }
    /* Disabled capture retains the same error and terminal status. */
    vm.failure = NULL;
    run = vm_execution_create(&vm, functions, NULL, NULL, NULL, &error);
    assert(run && vm_execution_advance(run, 10) == VM_TRAPPED);
    assert(vm_execution_destroy(run));
}

void resumable_contracts(void)
{
    failure_capture_contracts();
    empty_array_literals();
    literal_cache_lifetime_and_identity();
    ordinary_builtin_dispatch_preserves_host_boundary();
    request_fault_categories();
    result_and_argument_lifetimes();
    direct_indirect_calls_and_interleaved_sessions();
    iterators_survive_yields();
    deep_calls_and_suspended_cleanup();
    host_policy_and_exit();
}

/* Optional benchmark driver: capture output in a fake host, then write it only
 * after execution. Used to compare different instruction budgets on fixed bytes.
 */
static Value *capture_print(void *context, const char *name, Value **arguments,
                           size_t arity, const char **error)
{
    Buffer *output = context;
    if (strcmp(name, "print") || arity != 1) {
        *error = "unsupported benchmark host service";
        return NULL;
    }
    if (!render(output, arguments[0], false) || !buffer_text(output, "\n")) {
        *error = "native VM out of memory";
        return NULL;
    }
    return value_void();
}

void resumable_artifact(const char *path, size_t budget)
{
    assert(budget > 0);
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 1048576 && !fseek(file, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    Program program = {0};
    const char *error = NULL;
    assert(decode(bytes, (size_t)length, &program, &error) && verify(&program, &error));
    free(bytes);
    VM vm = {.program = &program};
    Buffer output = {0};
    VMExecution *run = vm_execution_create(&vm, program_function(&program, "main"), NULL,
                                          capture_print, &output, &error);
    assert(run && !error);
    VMExecutionStatus status;
    do {
        status = vm_execution_advance(run, budget);
    } while (status == VM_YIELDED);
    assert(status == VM_COMPLETED && !vm.error);
    assert(vm_execution_result(run)->kind == V_VOID);
    assert(vm_execution_destroy(run));
    free_program(&program);
    assert(fwrite(output.data, 1, output.length, stdout) == output.length);
    free(output.data);
}
