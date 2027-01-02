#include "fault_injection.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "console_read.h"
#include "value.h"
#include <assert.h>
#include <string.h>

void console_read_faults(void)
{
    fault_reset(0);
    int saved = dup(STDIN_FILENO);
    assert(saved >= 0);
    Value *limit = value_size(1);
    size_t baseline = fault_live(), injected = 0;
    bool completed = false;
    for (size_t failure = 1; failure < 100; failure++) {
        int descriptors[2];
        assert(pipe(descriptors) == 0 && dup2(descriptors[0], STDIN_FILENO) >= 0);
        close(descriptors[0]);
        assert(write(descriptors[1], "x", 1) == 1); close(descriptors[1]);
        VM vm = {0};
        fault_reset(failure);
        VMIOOwner *owner=io_owner_create();
        VMConsoleRead *operation = owner?console_read_start_owned(&vm,limit,owner):NULL;
        if (operation) {
            console_read_wait(operation);
            Value *result = console_read_result(operation);
            release(result);
            // Deliberately do not acknowledge: even a failed result allocation
            // must leave exactly the original byte available for recovery.
            console_read_destroy(operation);
        }
        assert(!io_owner_active(owner)); io_owner_release(owner);
        bool triggered = fault_triggered();
        size_t attempts = fault_attempts();
        fault_reset(0);
        Value *recovered = console_input_call(&vm, "console_input", &limit);
        assert(recovered && !strcmp(recovered->as.named.name, "Ok"));
        Value *option = recovered->as.named.values[0];
        assert(!strcmp(option->as.named.name, "Some"));
        Value *bytes = option->as.named.values[0];
        assert(bytes->as.bytes.length == 1 && bytes->as.bytes.data[0] == 'x');
        release(recovered);
        recovered = console_input_call(&vm, "console_input", &limit);
        assert(recovered && !strcmp(recovered->as.named.values[0]->as.named.name, "None"));
        release(recovered);
        assert(!console_read_active_count() && fault_live() == baseline && fault_descriptors() == 0);
        if (triggered) injected++;
        else {
            /* Every preceding allocation was injected, followed by one run
             * beyond the operation's actual allocation count. */
            assert(attempts + 1 == failure);
            completed = true;
            break;
        }
    }
    assert(completed && injected > 0);
    release(limit);
    assert(dup2(saved, STDIN_FILENO) >= 0); close(saved);
}
