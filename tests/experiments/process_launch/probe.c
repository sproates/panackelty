/* Opt-in diagnosis of the real host launcher. Wrappers record failures only;
 * they neither retry calls nor change the production launch sequence. */
#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>

typedef struct { volatile int stage, error, parent_group_error; } Observation;
static Observation *observation;
static const char *injected_stage;
static int observed_setpgid(pid_t pid, pid_t group);
static int observed_chdir(const char *path);
static int observed_dup2(int source, int target);
static int observed_execve(const char *path, char *const args[], char *const env[]);
#define setpgid observed_setpgid
#define chdir observed_chdir
#define dup2 observed_dup2
#define execve observed_execve
#include "host_capabilities.c"
#undef setpgid
#undef chdir
#undef dup2
#undef execve

static int observed_setpgid(pid_t pid, pid_t group)
{
    int result = pid == 0 && injected_stage && !strcmp(injected_stage, "setpgid")
        ? (errno = EIO, -1) : setpgid(pid, group), saved = errno;
    if (result < 0) {
        if (pid == 0) { observation->stage = 1; observation->error = saved; }
        else observation->parent_group_error = saved;
    }
    errno = saved;
    return result;
}
static int observed_chdir(const char *path)
{
    int result = injected_stage && !strcmp(injected_stage, "chdir")
        ? (errno = EIO, -1) : chdir(path), saved = errno;
    if (result < 0) { observation->stage = 2; observation->error = saved; }
    errno = saved;
    return result;
}
static int observed_dup2(int source, int target)
{
    const char *name = target == 0 ? "stdin" : target == 1 ? "stdout" : "stderr";
    int result = injected_stage && !strcmp(injected_stage, name)
        ? (errno = EIO, -1) : dup2(source, target), saved = errno;
    if (result < 0) { observation->stage = 3; observation->error = saved; }
    errno = saved;
    return result;
}
static int observed_execve(const char *path, char *const args[], char *const env[])
{
    int result = injected_stage && !strcmp(injected_stage, "execve")
        ? (errno = EIO, -1) : execve(path, args, env), saved = errno;
    observation->stage = 4; observation->error = saved;
    errno = saved;
    return result;
}
int main(int argc, char **argv)
{
    assert(argc == 3 || argc == 4);
    injected_stage = argc == 4 ? argv[3] : NULL;
    char *end = NULL;
    unsigned long count = strtoul(argv[2], &end, 10);
    assert(end && !*end && count > 0 && count <= 100000);
    observation = mmap(NULL, sizeof(*observation), PROT_READ | PROT_WRITE,
                       MAP_SHARED | MAP_ANON, -1, 0);
    assert(observation != MAP_FAILED);
    Value *arguments[7];
    arguments[0] = value_data(V_PATH, (const uint8_t *)argv[1], strlen(argv[1]));
    Value *version = value_data(V_STR, (const uint8_t *)"--version", 9);
    arguments[1] = value_sequence(V_ARRAY, &version, strcmp(argv[1], "/usr/bin/true") ? 1 : 0);
    release(version);
    arguments[2] = value_data(V_BYTES, NULL, 0);
    arguments[3] = value_data(V_PATH, (const uint8_t *)".", 1);
    arguments[4] = value_sequence(V_ARRAY, NULL, 0);
    arguments[5] = value_size(5000000000ULL); arguments[5]->kind = V_DURATION;
    arguments[6] = value_size(65536);
    for (size_t i = 0; i < 7; i++) assert(arguments[i]);
    size_t failures = 0, recovered_groups = 0, parent_failures = 0;
    const char *stages[] = {"parent-or-unknown", "setpgid", "chdir", "dup2", "execve"};
    for (unsigned long i = 0; i < count; i++) {
        observation->stage = observation->error = observation->parent_group_error = 0;
        VM vm = {0};
        Value *result = host_process_run_cancelable(&vm, arguments, false, NULL, NULL);
        assert(result);
        if (observation->parent_group_error) parent_failures++;
        if (!strcmp(result->as.named.name, "Error")) {
            Value *detail = result->as.named.values[0];
            size_t native = 0;
            assert(value_index(detail->as.named.values[2], &native));
            printf("failure iteration=%lu stage=%s errno=%zu observed_errno=%d parent_group_errno=%d code=%s\n",
                   i, stages[observation->stage], native, observation->error,
                   observation->parent_group_error, detail->as.named.values[1]->as.bytes.data);
            failures++;
        } else {
            size_t status = 0, signal = 0;
            Value *output = result->as.named.values[0];
            assert(value_index(output->as.named.values[0], &status));
            assert(value_index(output->as.named.values[1], &signal));
            if (status || signal) { printf("child-failure iteration=%lu exit=%zu signal=%zu\n", i, status, signal); failures++; }
            if (observation->stage == 1) recovered_groups++;
        }
        release(result);
        if ((i + 1) % 1000 == 0) printf("progress launches=%lu failures=%zu\n", i + 1, failures);
        fflush(stdout);
    }
    printf("summary launches=%lu failures=%zu recovered_group_errors=%zu parent_group_errors=%zu\n",
           count, failures, recovered_groups, parent_failures);
    for (size_t i = 0; i < 7; i++) release(arguments[i]);
    assert(munmap(observation, sizeof(*observation)) == 0);
    return failures ? 1 : 0;
}
