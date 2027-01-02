/* Deterministic host/lifecycle contracts, independent of an OS event loop. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "tasks.h"

#include "buffer.h"
#include "decode.h"
#include "render.h"
#include "state.h"
#include "verify.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *params[] = {"value"};
static Instruction identity[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
static Instruction printing[] = {{.op = OP_LOAD, .name = "value"},
                                 {.op = OP_CALL, .name = "print", .arity = 1},
                                 {.op = OP_RETURN}};
static Instruction repeated[] = {{.op = OP_LOAD, .name = "value"},
                                 {.op = OP_CALL, .name = "print", .arity = 1},
                                 {.op = OP_STORE, .name = "first"},
                                 {.op = OP_LOAD, .name = "value"},
                                 {.op = OP_CALL, .name = "print", .arity = 1},
                                 {.op = OP_RETURN}};
static Instruction indirect[] = {
    {.op = OP_CONST, .constant = {.tag = 3, .text = "print", .text_length = 5}},
    {.op = OP_LOAD, .name = "value"},
    {.op = OP_CALL_VALUE, .arity = 1},
    {.op = OP_RETURN}};
static Instruction nested[] = {{.op = OP_LOAD, .name = "value"},
                               {.op = OP_CALL, .name = "printing", .arity = 1},
                               {.op = OP_RETURN}};
static Instruction trap[] = {{.op = OP_MATCH_FAIL}};
static Instruction looping[] = {{.op = OP_JUMP, .target = 0}};
static Instruction exiting[] = {{.op = OP_LOAD, .name = "value"},
                                {.op = OP_CALL, .name = "process_exit", .arity = 1}};
static Function functions[] = {
    {.name = "identity", .params = params, .param_count = 1, .ins = identity, .ins_count = 2},
    {.name = "printing", .params = params, .param_count = 1, .ins = printing, .ins_count = 3},
    {.name = "repeated", .params = params, .param_count = 1, .ins = repeated, .ins_count = 6},
    {.name = "indirect", .params = params, .param_count = 1, .ins = indirect, .ins_count = 4},
    {.name = "trap", .params = params, .param_count = 1, .ins = trap, .ins_count = 1},
    {.name = "loop", .params = params, .param_count = 1, .ins = looping, .ins_count = 1},
    {.name = "exit", .params = params, .param_count = 1, .ins = exiting, .ins_count = 2},
    {.name = "nested", .params = params, .param_count = 1, .ins = nested, .ins_count = 3}};
static Program program = {.functions = functions, .count = 8};
static const VMTaskId root = {0};

static VMTasks *session(size_t capacity, size_t events)
{
    VM vm = {.program = &program};
    const char *error;
    VMTasks *tasks = vm_tasks_create(&vm, capacity, events, &error);
    assert(tasks && !error);
    return tasks;
}

static VMTaskId spawn(VMTasks *tasks, VMTaskId parent, size_t function, Value *value,
                      uint64_t deadline)
{
    const char *error;
    VMTaskId id = vm_tasks_spawn(tasks, parent, &functions[function], &value, deadline, &error);
    assert(id.slot && !error);
    return id;
}

static VMOperationId pending(VMTasks *tasks, VMTaskId task, Value *expected)
{
    VMOperationId operation;
    Value *input;
    assert(vm_tasks_pending(tasks, task, &operation, &input) && input == expected);
    assert(vm_tasks_status(tasks, task) == TASK_WAITING);
    return operation;
}

/* State waits use the task owner's poll_network path without granting TCP. */
static void state_waits_wake_at_unchanged_virtual_time(void)
{
    char *parameters[] = {"cell"};
    Instruction code[] = {{.op = OP_LOAD, .name = "cell"},
        {.op = OP_CALL, .name = "state_read", .arity = 1}, {.op = OP_RETURN}};
    Function function = {.name = "read_cell", .params = parameters, .param_count = 1,
                         .ins = code, .ins_count = 3};
    Program program = {.functions = &function, .count = 1};
    for (size_t mode = 0; mode < 3; mode++) {
        StateStatus status;
        Value *initial = value_size(42), *cell = state_create(initial, &status);
        assert(cell && status == STATE_OK);
        StateReservation reservation = {0};
        assert(state_reserve(cell, &reservation) == STATE_OK);
        VM vm = {.program = &program};
        const char *error = NULL;
        VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
        assert(tasks && !error);
        VMTaskId task = vm_tasks_spawn(tasks, root, &function, &cell, UINT64_MAX, &error);
        assert(task.slot && !error && vm_tasks_ready_roots(tasks) == 1);
        assert(vm_tasks_pump(tasks, 7, 100));
        assert(vm_tasks_status(tasks, task) == TASK_WAITING && vm_tasks_ready_roots(tasks) == 0);
        VMOperationId operation;
        Value *input;
        assert(!vm_tasks_pending(tasks, task, &operation, &input));
        for (size_t i = 0; i < 3; i++) {
            assert(vm_tasks_pump(tasks, 7, 0));
            assert(vm_tasks_status(tasks, task) == TASK_READY && vm_tasks_ready_roots(tasks) == 1);
        }
        /* READY permits another resume; it does not mean the reservation ended. */
        assert(vm_tasks_pump(tasks, 7, 1));
        assert(vm_tasks_status(tasks, task) == TASK_WAITING && vm_tasks_ready_roots(tasks) == 0);
        if (mode == 0) {
            state_abort(&reservation);
            assert(vm_tasks_pump(tasks, 7, 0));
            assert(vm_tasks_status(tasks, task) == TASK_READY && vm_tasks_ready_roots(tasks) == 1);
            assert(vm_tasks_pump(tasks, 7, 0) && vm_tasks_ready_roots(tasks) == 1);
            assert(vm_tasks_pump(tasks, 7, 1));
            assert(vm_tasks_status(tasks, task) == TASK_COMPLETED);
            assert(vm_tasks_result(tasks, task) == initial);
        } else {
            if (mode == 2) {
                assert(vm_tasks_pump(tasks, 7, 0) && vm_tasks_ready_roots(tasks) == 1);
            }
            assert(vm_tasks_cancel(tasks, task));
            assert(vm_tasks_status(tasks, task) == TASK_CANCELLED);
            assert(vm_tasks_result(tasks, task) == NULL);
            /* Cancelling the waiter must not release the separate owner's lease. */
            Value *snapshot = state_read(cell, &status);
            assert(!snapshot && status == STATE_BUSY);
            state_abort(&reservation);
        }
        assert(vm_tasks_ready_roots(tasks) == 0 && vm_tasks_terminal_count(tasks) == 1);
        assert(vm_tasks_cancel(tasks, task) && vm_tasks_pump(tasks, 7, 0));
        assert(vm_tasks_ready_roots(tasks) == 0 && vm_tasks_terminal_count(tasks) == 1);
        assert(vm_tasks_destroy(tasks) && cell->refs == 1);
        Value *snapshot = state_read(cell, &status);
        assert(status == STATE_OK && snapshot == initial);
        release(snapshot);
        release(cell);
        assert(initial->refs == 1);
        release(initial);
    }
}

static void ready_roots_follow_admission_and_transitions(void)
{
    Value *value = value_size(7);
    VMTasks *tasks = session(2, 1);
    const char *error;
    Value *invalid[] = {NULL};
    /* The slot starts READY, but failed execution admission must not publish it. */
    assert(!vm_tasks_spawn(tasks, root, &functions[0], invalid, UINT64_MAX, &error).slot);
    assert(error && vm_tasks_ready_roots(tasks) == 0);
    VMTaskId parent = spawn(tasks, root, 2, value, UINT64_MAX);
    assert(vm_tasks_ready_roots(tasks) == 1);
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_ready_roots(tasks) == 0);
    VMTaskId child = spawn(tasks, parent, 5, value, UINT64_MAX);
    assert(vm_tasks_status(tasks, child) == TASK_READY);
    assert(vm_tasks_status(tasks, parent) == TASK_WAITING);
    assert(vm_tasks_ready_roots(tasks) == 0);
    assert(!vm_tasks_spawn(tasks, root, &functions[0], &value, UINT64_MAX, &error).slot);
    assert(vm_tasks_ready_roots(tasks) == 0);
    for (size_t cycle = 0; cycle < 2; cycle++) {
        VMOperationId operation = pending(tasks, parent, value);
        assert(vm_tasks_complete(tasks, operation, NULL));
        assert(vm_tasks_ready_roots(tasks) == 0);
        assert(vm_tasks_pump(tasks, 0, 0));
        assert(vm_tasks_ready_roots(tasks) == 1);
        assert(vm_tasks_pump(tasks, 0, 0));
        assert(vm_tasks_ready_roots(tasks) == 1);
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_ready_roots(tasks) == 0);
    }
    assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
    assert(vm_tasks_cancel(tasks, child) && vm_tasks_cancel(tasks, parent));
    assert(vm_tasks_ready_roots(tasks) == 0);
    assert(vm_tasks_destroy(tasks));

    tasks = session(2, 2);
    VMTaskId first = spawn(tasks, root, 1, value, UINT64_MAX);
    VMTaskId second = spawn(tasks, root, 1, value, UINT64_MAX);
    assert(vm_tasks_ready_roots(tasks) == 2);
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_ready_roots(tasks) == 0);
    assert(vm_tasks_complete(tasks, pending(tasks, first, value), "root failure"));
    assert(vm_tasks_complete(tasks, pending(tasks, second, value), NULL));
    assert(vm_tasks_pump(tasks, 0, 0));
    assert(vm_tasks_status(tasks, first) == TASK_TRAPPED);
    assert(vm_tasks_status(tasks, second) == TASK_READY);
    assert(vm_tasks_ready_roots(tasks) == 1);
    assert(vm_tasks_cancel(tasks, second));
    assert(vm_tasks_ready_roots(tasks) == 0);
    assert(vm_tasks_cancel(tasks, first) && vm_tasks_cancel(tasks, second));
    assert(vm_tasks_pump(tasks, 0, 0) && vm_tasks_ready_roots(tasks) == 0);
    assert(vm_tasks_destroy(tasks));

    for (size_t mode = 0; mode < 4; mode++) {
        tasks = session(1, 1);
        parent = spawn(tasks, root, mode == 3 ? 0 : 1, value, mode == 2 ? 1 : UINT64_MAX);
        assert(vm_tasks_ready_roots(tasks) == 1);
        if (mode == 0) {
            assert(vm_tasks_cancel(tasks, parent));
        } else {
            assert(vm_tasks_pump(tasks, 0, 100));
            assert(vm_tasks_ready_roots(tasks) == 0);
            if (mode == 1) assert(vm_tasks_cancel(tasks, parent));
            if (mode == 2) {
                VMOperationId operation = pending(tasks, parent, value);
                assert(vm_tasks_complete(tasks, operation, NULL));
                assert(vm_tasks_pump(tasks, 1, 0));
                assert(vm_tasks_status(tasks, parent) == TASK_CANCELLED);
            }
        }
        assert(vm_tasks_ready_roots(tasks) == 0);
        assert(vm_tasks_cancel(tasks, parent));
        assert(vm_tasks_ready_roots(tasks) == 0);
        assert(vm_tasks_destroy(tasks));
    }
    assert(value->refs == 1);
    release(value);
}

static void settlement_after_clean_pumps(void)
{
    Value *value = value_size(7);
    for (size_t mode = 0; mode < 3; mode++) {
        VMTasks *tasks = session(3, 2);
        VMTaskId parent = spawn(tasks, root, 0, value, UINT64_MAX);
        VMTaskId first = spawn(tasks, parent, 1, value, mode == 2 ? 1 : UINT64_MAX);
        VMTaskId later = spawn(tasks, parent, 1, value, UINT64_MAX);
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
        VMOperationId first_operation = pending(tasks, first, value);
        VMOperationId later_operation = pending(tasks, later, value);
        for (size_t i = 0; i < 3; i++) {
            assert(vm_tasks_pump(tasks, 0, 0));
            assert(vm_tasks_terminal_count(tasks) == 0);
        }
        if (mode == 0) {
            assert(vm_tasks_complete(tasks, first_operation, NULL));
            assert(vm_tasks_pump(tasks, 0, 0));
            assert(vm_tasks_status(tasks, first) == TASK_READY);
            assert(vm_tasks_terminal_count(tasks) == 0);
            assert(vm_tasks_pump(tasks, 0, 100));
            assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
            assert(vm_tasks_terminal_count(tasks) == 1);
            assert(vm_tasks_pump(tasks, 0, 0));
            assert(vm_tasks_complete(tasks, later_operation, NULL));
            assert(vm_tasks_pump(tasks, 0, 100));
            assert(vm_tasks_status(tasks, parent) == TASK_COMPLETED);
        } else if (mode == 1) {
            /* The reverse pass visits the higher-index waiting sibling before
             * this child's failure cancels it and settles the joining parent. */
            assert(vm_tasks_complete(tasks, first_operation, "late child failure"));
            assert(vm_tasks_pump(tasks, 0, 0));
            assert(vm_tasks_status(tasks, first) == TASK_TRAPPED);
            assert(vm_tasks_status(tasks, later) == TASK_CANCELLED);
            assert(vm_tasks_status(tasks, parent) == TASK_TRAPPED);
        } else {
            /* Completion delivery at the new deadline does not defeat it. */
            assert(vm_tasks_complete(tasks, first_operation, NULL));
            assert(vm_tasks_pump(tasks, 1, 0));
            assert(vm_tasks_status(tasks, first) == TASK_CANCELLED);
            assert(vm_tasks_status(tasks, later) == TASK_CANCELLED);
            assert(vm_tasks_status(tasks, parent) == TASK_TRAPPED);
            assert(vm_tasks_pump(tasks, 1, 0));
        }
        assert(vm_tasks_terminal_count(tasks) == 3);
        assert(vm_tasks_cancel(tasks, parent) && vm_tasks_cancel(tasks, later));
        assert(vm_tasks_terminal_count(tasks) == 3);
        assert(!vm_tasks_complete(tasks, later_operation, NULL));
        assert(vm_tasks_destroy(tasks));
    }
    assert(value->refs == 1);
    release(value);
}

static void terminal_counts_follow_settled_transitions(void)
{
    Value *value = value_size(7);
    VMTasks *tasks = session(3, 1);
    VMTaskId parent = spawn(tasks, root, 0, value, UINT64_MAX);
    VMTaskId child = spawn(tasks, parent, 1, value, UINT64_MAX);
    assert(vm_tasks_terminal_count(tasks) == 0);
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
    assert(vm_tasks_terminal_count(tasks) == 0);
    VMOperationId operation = pending(tasks, child, value);
    assert(vm_tasks_complete(tasks, operation, NULL));
    assert(vm_tasks_pump(tasks, 0, 0));
    assert(vm_tasks_status(tasks, child) == TASK_READY);
    assert(vm_tasks_terminal_count(tasks) == 0);
    assert(vm_tasks_pump(tasks, 0, 1));
    assert(vm_tasks_terminal_count(tasks) == 2);
    assert(vm_tasks_cancel(tasks, parent) && vm_tasks_pump(tasks, 0, 0));
    assert(vm_tasks_terminal_count(tasks) == 2);
    VMTaskId later = spawn(tasks, root, 5, value, 1);
    assert(vm_tasks_terminal_count(tasks) == 2);
    assert(vm_tasks_pump(tasks, 1, 0));
    assert(vm_tasks_status(tasks, later) == TASK_CANCELLED);
    assert(vm_tasks_terminal_count(tasks) == 3);
    assert(vm_tasks_destroy(tasks));

    for (size_t mode = 0; mode < 4; mode++) {
        tasks = session(2, 1);
        parent = spawn(tasks, root, mode == 0 ? 4 : mode == 1 ? 6 : 1, value, UINT64_MAX);
        child = spawn(tasks, parent, 1, value, UINT64_MAX);
        assert(vm_tasks_pump(tasks, 0, 100));
        if (mode >= 2) {
            assert(vm_tasks_terminal_count(tasks) == 0);
            if (mode == 2) {
                operation = pending(tasks, parent, value);
                assert(vm_tasks_complete(tasks, operation, "terminal count test"));
                assert(vm_tasks_pump(tasks, 0, 0));
            } else {
                assert(vm_tasks_cancel(tasks, parent));
            }
        }
        assert(vm_tasks_terminal_count(tasks) == 2);
        assert(vm_tasks_cancel(tasks, child) && vm_tasks_cancel(tasks, parent));
        assert(vm_tasks_pump(tasks, 0, 0));
        assert(vm_tasks_terminal_count(tasks) == 2);
        assert(vm_tasks_destroy(tasks));
    }
    assert(value->refs == 1);
    release(value);
}

static void scoped_join_and_failure(void)
{
    Value *value = value_size(42);
    for (size_t fail = 0; fail < 3; fail++) {
        VMTasks *tasks = session(4, 4);
        VMTaskId parent = spawn(tasks, root, 0, value, UINT64_MAX);
        VMTaskId child = spawn(tasks, parent, 7, value, UINT64_MAX);
        VMTaskId grandchild = spawn(tasks, child, 3, value, UINT64_MAX);
        VMTaskId sibling = spawn(tasks, parent, 1, value, UINT64_MAX);
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
        assert(!vm_tasks_result(tasks, parent));
        VMOperationId first = pending(tasks, child, value);
        VMOperationId second = pending(tasks, grandchild, value);
        VMOperationId third = pending(tasks, sibling, value);
        assert(vm_tasks_complete(tasks, first, NULL));
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_status(tasks, child) == TASK_JOINING);
        if (fail == 1) {
            assert(vm_tasks_complete(tasks, second, "fake operation failed"));
        } else if (fail == 2) {
            assert(vm_tasks_cancel(tasks, grandchild));
        } else {
            assert(vm_tasks_complete(tasks, second, NULL));
            assert(vm_tasks_complete(tasks, third, NULL));
        }
        assert(vm_tasks_pump(tasks, 0, 100));
        if (fail) {
            assert(vm_tasks_status(tasks, parent) == TASK_TRAPPED);
            assert(vm_tasks_status(tasks, child) == TASK_TRAPPED);
            assert(vm_tasks_status(tasks, sibling) == TASK_CANCELLED);
            assert(vm_tasks_status(tasks, grandchild) ==
                   (fail == 1 ? TASK_TRAPPED : TASK_CANCELLED));
            if (fail == 1) {
                assert(!strcmp(vm_tasks_error(tasks, grandchild), "fake operation failed"));
            }
            assert(!vm_tasks_complete(tasks, third, NULL));
        } else {
            assert(vm_tasks_status(tasks, parent) == TASK_COMPLETED);
            assert(vm_tasks_status(tasks, child) == TASK_COMPLETED);
            assert(vm_tasks_result(tasks, parent) == value);
            assert(vm_tasks_result(tasks, child)->kind == V_VOID);
            assert(vm_tasks_cancel(tasks, parent));
            assert(vm_tasks_status(tasks, parent) == TASK_COMPLETED);
        }
        VMTaskStats stats = vm_tasks_stats(tasks);
        assert(stats.registered == 3 && stats.released == 3 && !stats.queued);
        assert(vm_tasks_destroy(tasks) && value->refs == 1);
    }
    release(value);
}

static void stale_operations_and_backpressure(void)
{
    Value *value = value_size(9);
    VMTasks *tasks = session(2, 1), *other = session(1, 1);
    VMTaskId first = spawn(tasks, root, 2, value, UINT64_MAX);
    VMTaskId second = spawn(tasks, root, 1, value, UINT64_MAX);
    VMTaskId foreign = spawn(other, root, 1, value, UINT64_MAX);
    assert(vm_tasks_pump(tasks, 0, 100) && vm_tasks_pump(other, 0, 100));
    VMOperationId old = pending(tasks, first, value);
    VMOperationId next = pending(tasks, second, value);
    assert(!vm_tasks_complete(other, old, NULL));
    assert(vm_tasks_status(tasks, foreign) == TASK_INVALID);
    VMOperationId forged = old;
    forged.generation++;
    assert(!vm_tasks_complete(tasks, forged, NULL));
    assert(vm_tasks_complete(tasks, old, NULL));
    assert(!vm_tasks_complete(tasks, old, NULL));
    assert(!vm_tasks_complete(tasks, next, NULL));
    assert(vm_tasks_status(tasks, first) == TASK_WAITING); /* enqueue is not execution */
    assert(vm_tasks_pump(tasks, 0, 100));
    VMOperationId current = pending(tasks, first, value);
    assert(current.generation == old.generation + 1);
    assert(!vm_tasks_complete(tasks, old, NULL));
    assert(vm_tasks_complete(tasks, next, NULL));
    assert(vm_tasks_pump(tasks, 0, 0));
    assert(vm_tasks_status(tasks, second) == TASK_READY);
    assert(vm_tasks_complete(tasks, current, NULL));
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_status(tasks, first) == TASK_COMPLETED);
    assert(vm_tasks_status(tasks, second) == TASK_COMPLETED);
    const char *error;
    assert(!vm_tasks_spawn(tasks, root, functions, &value, UINT64_MAX, &error).slot && error);
    assert(!vm_tasks_spawn(other, first, functions, &value, UINT64_MAX, &error).slot);
    assert(vm_tasks_stats(tasks).registered == 3 && vm_tasks_stats(tasks).released == 3);
    assert(vm_tasks_destroy(tasks));
    tasks = session(1, 1);
    assert(!vm_tasks_complete(tasks, current, NULL)); /* destroyed session identity */
    assert(vm_tasks_destroy(tasks) && vm_tasks_destroy(other) && value->refs == 1);
    release(value);
}

static void admission_and_completed_child_lifetime(void)
{
    Value *value = value_size(31);
    VMTasks *tasks = session(5, 2);
    VMTaskId parent = spawn(tasks, root, 1, value, UINT64_MAX);
    VMTaskId completed = spawn(tasks, parent, 0, value, UINT64_MAX);
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_result(tasks, completed) == value);
    const char *error;
    assert(!vm_tasks_spawn(tasks, completed, functions, &value, UINT64_MAX, &error).slot);
    VMTaskId late_child = spawn(tasks, parent, 1, value, UINT64_MAX);
    assert(vm_tasks_complete(tasks, pending(tasks, parent, value), NULL));
    assert(vm_tasks_pump(tasks, 0, 100));
    assert(vm_tasks_status(tasks, parent) == TASK_JOINING);
    assert(!vm_tasks_spawn(tasks, parent, functions, &value, UINT64_MAX, &error).slot);
    assert(vm_tasks_cancel(tasks, parent));
    assert(vm_tasks_status(tasks, late_child) == TASK_CANCELLED);
    assert(vm_tasks_status(tasks, completed) == TASK_COMPLETED);
    assert(vm_tasks_result(tasks, completed) == value);
    assert(vm_tasks_destroy(tasks) && value->refs == 1);
    release(value);
}

static void cancellation_at_each_transition(void)
{
    Value *value = value_size(11);
    for (size_t stage = 0; stage < 6; stage++) {
        for (size_t destroy = 0; destroy < 2; destroy++) {
            VMTasks *tasks = session(2, 2);
            VMTaskId parent = spawn(tasks, root, 0, value, UINT64_MAX);
            VMTaskId child = spawn(tasks, parent, 1, value, UINT64_MAX);
            VMOperationId operation = {0};
            if (stage) {
                assert(vm_tasks_pump(tasks, 0, stage == 1 ? 2 : 100));
            }
            if (stage >= 2) {
                operation = pending(tasks, child, value);
            }
            if (stage >= 3) {
                assert(vm_tasks_complete(tasks, operation, NULL));
            }
            if (stage >= 4) {
                assert(vm_tasks_pump(tasks, 0, stage == 4 ? 0 : 100));
            }
            if (!destroy) {
                assert(vm_tasks_cancel(tasks, parent));
                assert(vm_tasks_cancel(tasks, parent));
                assert(vm_tasks_status(tasks, parent) ==
                       (stage == 5 ? TASK_COMPLETED : TASK_CANCELLED));
                assert(vm_tasks_status(tasks, child) ==
                       (stage == 5 ? TASK_COMPLETED : TASK_CANCELLED));
                assert(!vm_tasks_complete(tasks, operation, NULL));
                assert(vm_tasks_pump(tasks, 0, 100)); /* stale queued event drains safely */
                VMTaskStats stats = vm_tasks_stats(tasks);
                assert(stats.registered == stats.released && !stats.queued);
            }
            assert(vm_tasks_destroy(tasks) && value->refs == 1);
        }
    }
    release(value);
}

static void deadlines_fairness_and_terminal_outcomes(void)
{
    Value *value = value_size(7);
    VMTasks *tasks = session(5, 2);
    VMTaskId parent = spawn(tasks, root, 5, value, 10);
    VMTaskId child = spawn(tasks, parent, 1, value, 100);
    VMTaskId earlier = spawn(tasks, parent, 5, value, 3);
    VMTaskId independent = spawn(tasks, root, 0, value, UINT64_MAX);
    assert(vm_tasks_next_deadline(tasks) == 3);
    assert(vm_tasks_pump(tasks, 0, 8));
    assert(vm_tasks_status(tasks, independent) == TASK_COMPLETED); /* CPU loop cannot starve it */
    VMOperationId operation = pending(tasks, child, value);
    assert(vm_tasks_pump(tasks, 3, 0));
    assert(vm_tasks_status(tasks, earlier) == TASK_CANCELLED);
    assert(vm_tasks_status(tasks, child) == TASK_CANCELLED);
    assert(vm_tasks_status(tasks, parent) == TASK_TRAPPED);
    assert(!vm_tasks_complete(tasks, operation, NULL));
    assert(vm_tasks_next_deadline(tasks) == UINT64_MAX);
    assert(!vm_tasks_pump(tasks, 2, 100));
    assert(vm_tasks_destroy(tasks));

    tasks = session(3, 1);
    parent = spawn(tasks, root, 0, value, 10);
    child = spawn(tasks, parent, 1, value, 100);
    independent = spawn(tasks, root, 5, value, UINT64_MAX);
    assert(vm_tasks_next_deadline(tasks) == 10);
    assert(vm_tasks_pump(tasks, 9, 20));
    operation = pending(tasks, child, value);
    assert(vm_tasks_complete(tasks, operation, NULL));
    assert(vm_tasks_pump(tasks, 10, 0)); /* delivered operation does not defeat task deadline */
    assert(vm_tasks_status(tasks, parent) == TASK_CANCELLED);
    assert(vm_tasks_status(tasks, child) == TASK_CANCELLED);
    assert(vm_tasks_status(tasks, independent) == TASK_READY);
    assert(vm_tasks_destroy(tasks));

    for (size_t function = 4; function <= 6; function += 2) {
        tasks = session(2, 1);
        parent = spawn(tasks, root, function, value, UINT64_MAX);
        child = spawn(tasks, parent, 1, value, UINT64_MAX);
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_status(tasks, parent) == (function == 4 ? TASK_TRAPPED : TASK_EXITED));
        assert(vm_tasks_status(tasks, child) == TASK_CANCELLED);
        if (function == 6) {
            assert(vm_tasks_exit_status(tasks, parent) == 7);
        } else {
            assert(vm_tasks_error(tasks, parent));
        }
        assert(vm_tasks_pump(tasks, 0, 100));
        assert(vm_tasks_destroy(tasks));
    }
    assert(value->refs == 1);
    release(value);
}

typedef struct {
    VMExecution *execution;
    Value *input;
} PendingHost;

static bool reentrant_wait(void *context, Value *input, const char **error)
{
    PendingHost *host = context;
    (void)error;
    host->input = retain(input);
    assert(vm_execution_advance(host->execution, 1) == VM_BUSY);
    assert(!vm_execution_complete_print(host->execution, NULL));
    assert(!vm_execution_destroy(host->execution));
    return true;
}

static void pending_execution_rejects_reentry(void)
{
    VM vm = {.program = &program};
    Value *value = value_size(5);
    PendingHost host = {0};
    const char *error;
    host.execution =
        vm_execution_create_pending(&vm, &functions[3], &value, reentrant_wait, &host, &error);
    assert(host.execution && !error);
    assert(!vm_execution_complete_print(host.execution, NULL));
    assert(vm_execution_advance(host.execution, 100) == VM_WAITING);
    assert(vm_execution_advance(host.execution, 100) == VM_WAITING);
    assert(host.input == value);
    assert(vm_execution_complete_print(host.execution, NULL));
    assert(!vm_execution_complete_print(host.execution, NULL));
    assert(vm_execution_advance(host.execution, 100) == VM_COMPLETED);
    assert(vm_execution_result(host.execution)->kind == V_VOID);
    release(host.input);
    assert(vm_execution_destroy(host.execution) && value->refs == 1);
    release(value);
}

static void reusable_roots_keep_incarnations_and_outcomes_separate(void)
{
    VM vm = {.program = &program};
    const char *error = NULL;
    VMTasks *tasks = vm_tasks_create_reusable(&vm, 2, 2, &error);
    assert(tasks && !error);
    Value *value = value_size(42);
    VMTaskId prior = {0};
    for (size_t cycle = 0; cycle < 512; cycle++) {
        VMTaskId task = spawn(tasks, root, 0, value, UINT64_MAX);
        assert(task.slot == 1 && task.incarnation == cycle + 1);
        assert(!vm_tasks_retire(tasks, task));
        if (prior.slot) {
            assert(vm_tasks_status(tasks, prior) == TASK_INVALID);
            assert(!vm_tasks_cancel(tasks, prior) && !vm_tasks_retire(tasks, prior));
        }
        assert(!vm_tasks_spawn(tasks, task, &functions[0], &value, UINT64_MAX, &error).slot);
        assert(error);
        assert(vm_tasks_pump(tasks, 0, 8));
        assert(vm_tasks_status(tasks, task) == TASK_COMPLETED);
        assert(vm_tasks_terminal_count(tasks) == 1);
        Value *saved = retain(vm_tasks_result(tasks, task));
        assert(saved == value && vm_tasks_retire(tasks, task));
        assert(vm_tasks_terminal_count(tasks) == 0 && vm_tasks_ready_roots(tasks) == 0);
        assert(vm_tasks_status(tasks, task) == TASK_INVALID && !vm_tasks_result(tasks, task));
        assert(saved->kind == V_NAT);
        release(saved);
        assert(vm_tasks_next_deadline(tasks) == UINT64_MAX);
        assert(vm_tasks_pump(tasks, 0, 1)); /* Empty recycled slots are not tasks. */
        prior = task;
    }
    VMTaskId first = spawn(tasks, root, 5, value, UINT64_MAX);
    VMTaskId second = spawn(tasks, root, 5, value, UINT64_MAX);
    assert(!vm_tasks_spawn(tasks, root, &functions[0], &value, UINT64_MAX, &error).slot && error);
    assert(vm_tasks_cancel(tasks, first) && vm_tasks_retire(tasks, first));
    VMTaskId replacement = spawn(tasks, root, 0, value, UINT64_MAX);
    assert(replacement.slot == first.slot && replacement.incarnation != first.incarnation);
    assert(vm_tasks_pump(tasks, 0, 8));
    assert(vm_tasks_status(tasks, replacement) == TASK_COMPLETED);
    assert(vm_tasks_status(tasks, second) == TASK_READY); /* Same-scope roots are peers. */
    assert(vm_tasks_cancel(tasks, second));
    assert(vm_tasks_retire(tasks, second) && vm_tasks_retire(tasks, replacement));
    assert(vm_tasks_destroy(tasks));
    release(value);
}

static void reusable_roots_discard_old_completions(void)
{
    VM vm = {.program = &program};
    const char *error;
    VMTasks *tasks = vm_tasks_create_reusable(&vm, 1, 2, &error);
    Value *value = value_size(7);
    assert(tasks && !error);
    VMTaskId old = spawn(tasks, root, 1, value, UINT64_MAX);
    assert(vm_tasks_pump(tasks, 0, 8));
    VMOperationId stale = pending(tasks, old, value);
    assert(vm_tasks_idle(tasks));
    assert(vm_tasks_complete(tasks, stale, NULL));
    assert(!vm_tasks_idle(tasks));
    assert(vm_tasks_cancel(tasks, old) && vm_tasks_retire(tasks, old));
    VMTaskId next = spawn(tasks, root, 1, value, UINT64_MAX);
    assert(!vm_task_id_equal(old, next));
    assert(vm_tasks_wait(tasks, stale) == TASK_WAIT_NONE);
    assert(!vm_tasks_complete(tasks, stale, NULL));
    assert(vm_tasks_pump(tasks, 0, 8));
    VMOperationId current = pending(tasks, next, value);
    assert(current.generation == stale.generation);
    assert(current.task.incarnation != stale.task.incarnation);
    assert(!vm_tasks_complete(tasks, stale, NULL));
    assert(vm_tasks_complete(tasks, current, NULL));
    assert(vm_tasks_pump(tasks, 0, 8));
    assert(vm_tasks_status(tasks, next) == TASK_COMPLETED);
    assert(vm_tasks_retire(tasks, next));
    VMTaskStats stats = vm_tasks_stats(tasks);
    assert(stats.registered == 2 && stats.released == 2 && stats.queued == 0);
    assert(vm_tasks_destroy(tasks));
    tasks = session(1, 1);
    next = spawn(tasks, root, 0, value, UINT64_MAX);
    assert(vm_tasks_pump(tasks, 0, 8));
    assert(!vm_tasks_retire(tasks, next)); /* Legacy fixed admission stays fixed. */
    assert(!vm_tasks_spawn(tasks, root, &functions[0], &value, UINT64_MAX, &error).slot && error);
    assert(vm_tasks_destroy(tasks));
    release(value);
}

void task_contracts(void)
{
    reusable_roots_keep_incarnations_and_outcomes_separate();
    reusable_roots_discard_old_completions();
    state_waits_wake_at_unchanged_virtual_time();
    ready_roots_follow_admission_and_transitions();
    settlement_after_clean_pumps();
    terminal_counts_follow_settled_transitions();
    const char *error;
    VM vm = {.program = &program};
    assert(!vm_tasks_create(&vm, 0, 1, &error) && error);
    assert(!vm_tasks_create(&vm, 1, 0, &error) && error);
    assert(!vm_tasks_create(&vm, SIZE_MAX, 1, &error) && error);
    assert(!vm_tasks_create(&vm, 1, SIZE_MAX, &error) && error);
    scoped_join_and_failure();
    stale_operations_and_backpressure();
    admission_and_completed_child_lifetime();
    cancellation_at_each_transition();
    deadlines_fairness_and_terminal_outcomes();
    pending_execution_rejects_reentry();
}

/* Replay the independently expected bytecode corpus through pending host calls,
 * keeping the original stdout oracle. One instruction per pump forces
 * suspension across locals, calls and iteration, not just synthetic flat
 * instruction lists. */
void task_artifact(const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 1048576 && !fseek(file, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    Program loaded = {0};
    const char *error;
    assert(decode(bytes, (size_t)length, &loaded, &error) && verify(&loaded, &error));
    free(bytes);
    VM vm = {.program = &loaded};
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    assert(tasks && !error);
    VMTaskId task =
        vm_tasks_spawn(tasks, root, program_function(&loaded, "main"), NULL, UINT64_MAX, &error);
    assert(task.slot && !error);
    Buffer output = {0};
    size_t turns = 0;
    while (vm_tasks_status(tasks, task) == TASK_READY ||
           vm_tasks_status(tasks, task) == TASK_WAITING) {
        assert(++turns < 1000000 && vm_tasks_pump(tasks, 0, 1));
        VMOperationId operation;
        Value *input;
        if (vm_tasks_pending(tasks, task, &operation, &input)) {
            assert(render(&output, input, false) && buffer_text(&output, "\n"));
            assert(vm_tasks_complete(tasks, operation, NULL));
        }
    }
    assert(vm_tasks_status(tasks, task) == TASK_COMPLETED);
    assert(vm_tasks_result(tasks, task)->kind == V_VOID);
    VMTaskStats stats = vm_tasks_stats(tasks);
    assert(stats.registered && stats.registered == stats.released && !stats.queued);
    assert(vm_tasks_destroy(tasks));
    free_program(&loaded);
    assert(fwrite(output.data, 1, output.length, stdout) == output.length);
    free(output.data);
}
