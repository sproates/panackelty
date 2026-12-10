/* Verified bytecode can build deep values without a deep call/operand stack. */
#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "render.h"
#include "verify.h"
#include "vm.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

/* This is a regression workload, not a new language nesting limit. */
enum { VALUE_DEPTH = 30000 };

typedef struct { uint8_t shape; unsigned finish; } DepthCase;

static void *verified_depth(void *argument)
{
    DepthCase *test = argument;
    uint32_t end = VALUE_DEPTH;
    char *fields[] = {"child"};
    Instruction code[] = {
        {.op = OP_CONST, .constant = {.tag = 4, .boolean = true}},
        {.op = OP_STORE, .name = "root"},
        {.op = OP_CONST, .constant = {.tag = 0}},
        {.op = OP_CONST, .constant = {.tag = 0,
            .number = {.sign = 1, .len = 1, .limbs = &end}}},
        {.op = OP_MAKE_RANGE}, {.op = OP_ITER_INIT, .name = "cursor"},
        {.op = OP_ITER_NEXT, .name = "cursor", .name2 = "i", .target = 11},
        {.op = OP_LOAD, .name = "root"},
        {.op = test->shape, .count = 1, .name = "Box", .name2 = "Box", .items = fields},
        {.op = OP_STORE, .name = "root"}, {.op = OP_JUMP, .target = 6},
        {.op = OP_LOAD, .name = "root"},
        {.op = test->finish == 1 ? OP_MATCH_FAIL : OP_RETURN},
        {.op = OP_RETURN}};
    char *compare_params[] = {"left", "right"};
    Instruction compare[] = {{.op = OP_LOAD, .name = "left"},
        {.op = OP_LOAD, .name = "right"}, {.op = OP_BINARY, .code = 5}, {.op = OP_RETURN}};
    char *capture[] = {"capture"};
    Instruction body[] = {{.op = OP_LOAD, .name = "capture"}, {.op = OP_RETURN}};
    Instruction wrap[] = {
        {.op = OP_CONST, .constant = {.tag = 3, .text = "body", .text_length = 4}},
        {.op = OP_LOAD, .name = "capture"}, {.op = OP_MAKE_ARRAY, .count = 1},
        {.op = OP_CONST, .constant = {.tag = 0}},
        {.op = OP_CALL, .name = "$intrinsic_closure", .arity = 3}, {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "body", .pure = true, .params = capture, .param_count = 1,
         .ins = body, .ins_count = 2},
        {.name = "compare", .pure = true, .params = compare_params, .param_count = 2,
         .ins = compare, .ins_count = 4},
        {.name = "main", .ins = code, .ins_count = 14},
        {.name = "wrap", .pure = true, .params = capture, .param_count = 1,
         .ins = wrap, .ins_count = 6}};
    Program program = {.functions = functions, .count = 4};
    const char *error = NULL;
    assert(verify(&program, &error) && !error);
    VM vm = {.program = &program};
    VMExecution *run = vm_execution_create(&vm, &functions[2], NULL, NULL, NULL, &error);
    assert(run && !error);
    /* Stop with root owned by the frame, or complete/trap with that same graph. */
    size_t budget = test->finish == 2 ? 6 + 5 * VALUE_DEPTH : 7 + 5 * VALUE_DEPTH + 2;
    VMExecutionStatus status = vm_execution_advance(run, budget);
    assert(status == (test->finish == 2 ? VM_YIELDED :
                      test->finish == 1 ? VM_TRAPPED : VM_COMPLETED));
    if (test->finish == 0) {
        Value *value = vm_execution_result(run);
        /* Equality must walk independent graphs, not only an aliased root.
         * A different deepest leaf exercises the whole unequal traversal. */
        VM comparisons = {.program = &program};
        for (unsigned mode = 0; mode < 3; mode++) {
            code[0].constant.boolean = mode != 2;
            Value *other = mode == 0 ? retain(value) : execute(&comparisons, &functions[2], NULL);
            assert(other && !comparisons.error);
            Value *arguments[] = {value, other};
            Value *equal = execute(&comparisons, &functions[1], arguments);
            assert(equal && equal->kind == V_BOOL && equal->as.boolean == (mode != 2));
            release(equal);
            release(other);
        }
        code[0].constant.boolean = true;
        Buffer text = {0};
        assert(value && render(&text, value, false));
        const char *prefix = test->shape == OP_MAKE_ARRAY ? "[" :
                             test->shape == OP_MAKE_RECORD ? "Box(child: " : "Box(";
        size_t width = strlen(prefix);
        assert(text.length == VALUE_DEPTH * (width + 1) + 4);
        for (size_t i = 0; i < VALUE_DEPTH; i++)
            assert(!memcmp(text.data + i * width, prefix, width));
        assert(!memcmp(text.data + VALUE_DEPTH * width, "true", 4));
        for (size_t i = VALUE_DEPTH * width + 4; i < text.length; i++)
            assert(text.data[i] == (test->shape == OP_MAKE_ARRAY ? ']' : ')'));
        free(text.data);
        /* Capture admission also walks this graph; the closure retains it after
         * the execution is destroyed. Rendering a closure remains opaque. */
        VM wrapper = {.program = &program};
        Value *closure = execute(&wrapper, &functions[3], &value);
        assert(closure && closure->kind == V_CLOSURE && !wrapper.error);
        assert(vm_execution_destroy(run));
        text = (Buffer){0};
        assert(render(&text, closure, false) && !strcmp(text.data, "<closure>"));
        free(text.data);
        release(closure);
    } else {
        assert(vm_execution_destroy(run));
    }
    return NULL;
}

static void terminal_equality_contracts(void)
{
    uint32_t one = 1, ten = 10, two = 2;
    uint8_t bytes[] = {'a', 0, 'b'}, different[] = {'a', 0, 'c'};
    Value values[] = {{.kind = V_NAT, .as.integer = {1, 1, &one}},
                      {.kind = V_INT, .as.integer = {-1, 1, &one}},
                      {.kind = V_DURATION, .as.integer = {1, 1, &one}},
                      {.kind = V_INSTANT, .as.integer = {1, 1, &one}},
                      {.kind = V_RAT, .as.rational = {{1, 1, &one}, {1, 1, &two}}},
                      {.kind = V_DEC, .as.decimal = {.coefficient = {1, 1, &one}}},
                      {.kind = V_STR, .as.bytes = {.length = 3, .data = bytes}},
                      {.kind = V_BYTES, .as.bytes = {.length = 3, .data = bytes}},
                      {.kind = V_PATH, .as.bytes = {.length = 3, .data = bytes}},
                      {.kind = V_BOOL, .as.boolean = true},
                      {.kind = V_UNIT},
                      {.kind = V_VOID},
                      {.kind = V_ARRAY},
                      {.kind = V_SET},
                      {.kind = V_MAP},
                      {.kind = V_RECORD, .as.named = {.name = "Empty"}},
                      {.kind = V_VARIANT, .as.named = {.name = "Empty"}},
                      {.kind = V_CLOSURE, .as.named = {.name = "Empty"}}};
    Value copies[sizeof(values) / sizeof(*values)];
    Value *left[sizeof(values) / sizeof(*values)], *right[sizeof(values) / sizeof(*values)];
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); i++) {
        copies[i] = values[i];
        left[i] = &values[i];
        right[i] = &copies[i];
        assert(value_equal(left[i], left[i]) == VALUE_EQUAL);
        assert(value_equal(left[i], right[i]) == VALUE_EQUAL);
        assert(value_equal(left[i], &values[(i + 1) % (sizeof(values) / sizeof(*values))]) ==
               VALUE_UNEQUAL);
    }
    copies[5].as.decimal.coefficient.limbs = &ten;
    copies[5].as.decimal.exponent = -1;
    assert(value_equal(&values[5], &copies[5]) == VALUE_EQUAL);
    Value zero = {.kind = V_DEC}, negative_zero = {.kind = V_DEC};
    negative_zero.as.decimal.negative_zero = true;
    assert(value_equal(&zero, &negative_zero) == VALUE_EQUAL);
    for (size_t i = 6; i <= 8; i++) {
        copies[i].as.bytes.data = different;
        assert(value_equal(&values[i], &copies[i]) == VALUE_UNEQUAL);
        copies[i] = values[i];
    }
    Value resource = {.kind = V_STATE}, other_resource = {.kind = V_STATE};
    assert(value_equal(&resource, &resource) == VALUE_EQUAL);
    assert(value_equal(&resource, &other_resource) == VALUE_UNEQUAL);
    /* Mixed siblings exercise continuation after scalar, empty and aliased children. */
    Value a = {.kind = V_ARRAY,
               .as.sequence = {.count = sizeof(left) / sizeof(*left), .items = left}};
    Value b = {.kind = V_ARRAY,
               .as.sequence = {.count = sizeof(right) / sizeof(*right), .items = right}};
    assert(value_equal(&a, &b) == VALUE_EQUAL);
    copies[17].as.named.name = "Other";
    assert(value_equal(&a, &b) == VALUE_UNEQUAL);
    copies[17] = values[17];
    Value *nested_left[] = {&a, &a}, *nested_right[] = {&a, &b};
    Value x = {.kind = V_ARRAY, .as.sequence = {.count = 2, .items = nested_left}};
    Value y = {.kind = V_ARRAY, .as.sequence = {.count = 2, .items = nested_right}};
    assert(value_equal(&x, &y) == VALUE_EQUAL);
    /* The propagated root flag wins even when identity or kind could decide.
     * Invalid child storage demonstrates that rejection precedes traversal. */
    a.worker_endpoint_contained = true;
    a.as.sequence.items = NULL;
    assert(value_equal(&a, &a) == VALUE_EQUALITY_ERROR);
    assert(value_equal(&a, &resource) == VALUE_EQUALITY_ERROR);
    assert(value_equal(&resource, &a) == VALUE_EQUALITY_ERROR);
    assert(value_equal(&b, &a) == VALUE_EQUALITY_ERROR);
    Value *ordered[] = {&values[1], &values[0]};
    for (size_t i = 0; i < 3; i++) {
        ValueKind kind = i == 0 ? V_ARRAY : i == 1 ? V_SET : V_MAP;
        Value first = {.kind = kind, .as.sequence = {.count = 2, .items = left}};
        Value second = {.kind = kind, .as.sequence = {.count = 2, .items = ordered}};
        assert(value_equal(&first, &second) == VALUE_UNEQUAL);
        second.as.sequence.items = right;
        assert(value_equal(&first, &second) == VALUE_EQUAL);
    }
}

void value_depth_contracts(void)
{
    terminal_equality_contracts();
    const uint8_t shapes[] = {OP_MAKE_ARRAY, OP_MAKE_RECORD, OP_MAKE_VARIANT};
    for (size_t shape = 0; shape < sizeof(shapes); shape++) {
        for (unsigned finish = 0; finish < 3; finish++) {
            fflush(NULL);
            pid_t child = fork();
            assert(child >= 0);
            if (child == 0) {
                struct rlimit core = {0, 0};
                assert(setrlimit(RLIMIT_CORE, &core) == 0);
                alarm(30);
                /* RLIMIT_STACK does not reliably shrink an existing macOS main
                 * stack. An explicit pthread stack gives both platforms the
                 * same bound, including sanitizer builds. */
                pthread_attr_t attributes;
                pthread_t thread;
                assert(pthread_attr_init(&attributes) == 0);
                assert(pthread_attr_setstacksize(&attributes, 512 * 1024) == 0);
                DepthCase test = {shapes[shape], finish};
                assert(pthread_create(&thread, &attributes, verified_depth, &test) == 0);
                assert(pthread_attr_destroy(&attributes) == 0);
                assert(pthread_join(thread, NULL) == 0);
                _exit(0);
            }
            int status;
            assert(waitpid(child, &status, 0) == child);
            if (!WIFEXITED(status) || WEXITSTATUS(status))
                fprintf(stderr, "value-depth shape=%u finish=%u status=%d\n",
                        shapes[shape], finish, status);
            assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
        }
    }
}
