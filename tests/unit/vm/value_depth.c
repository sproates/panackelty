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

void value_depth_contracts(void)
{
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
