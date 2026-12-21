/* Fault injection wraps the platform rename in this test translation unit only. */
#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE
#define _DEFAULT_SOURCE
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
static int crash_after;
static int cleanup_race;
static int test_unlinkat(int directory, const char *name, int flags);
#define unlinkat test_unlinkat
#ifdef __APPLE__
static int test_rename(int from, const char *source, int to, const char *target, unsigned int flags) {
    int result = renameatx_np(from, source, to, target, flags);
    if (!result && crash_after && --crash_after == 0) _exit(86);
    return result;
}
#define renameatx_np test_rename
#else
static long test_syscall(long number, ...) {
    va_list arguments; va_start(arguments, number);
    int from = va_arg(arguments, int); const char *source = va_arg(arguments, const char *);
    int to = va_arg(arguments, int); const char *target = va_arg(arguments, const char *);
    int flags = va_arg(arguments, int); va_end(arguments);
    long result = syscall(number, from, source, to, target, flags);
    if (!result && crash_after && --crash_after == 0) _exit(86);
    return result;
}
#define syscall test_syscall
#endif
#define main invocation_runner_main
#include "../src/packages/application_runner.c"
#undef main
#undef unlinkat

static void require(int condition, const char *message) {
    if (!condition) { fprintf(stderr, "invocation recovery: %s\n", message); exit(1); }
}
static int test_unlinkat(int directory, const char *name, int flags) {
    if (cleanup_race && !strcmp(name, "supervisor")) {
        pid_t contender = fork(); require(contender >= 0, "cleanup contender fork");
        if (!contender) {
            /* The contender must not inherit the normal finisher's locks. */
            for (int descriptor = 3; descriptor < 1024; descriptor++) close(descriptor);
            _exit(invocation_recover("roots", "history") != 0 ? 0 : 1);
        }
        int status;
        require(waitpid(contender, &status, 0) == contender && WIFEXITED(status) && WEXITSTATUS(status) == 0,
            "normal finish must hold its lock through record unlink");
    }
    return unlinkat(directory, name, flags);
}
static void record(const char *directory) {
    require(!mkdir(directory, 0700), "create record directory");
    int root = open(directory, O_RDONLY | O_DIRECTORY);
    int file = openat(root, "supervisor", O_WRONLY | O_CREAT | O_EXCL, 0600);
    const char *contents = INVOCATION_MARKER "123\n";
    require(file >= 0 && write(file, contents, strlen(contents)) == (ssize_t)strlen(contents), "write record");
    close(file); close(root);
}
int main(void) {
    char temporary[] = "/tmp/panack-invocation.XXXXXX";
    require(mkdtemp(temporary) != NULL && !chdir(temporary), "temporary directory");
    require(!mkdir("roots", 0700) && !mkdir("history", 0700), "stores");
    record("roots/use.first"); record("roots/use.second");
    pid_t child = fork(); require(child >= 0, "fork");
    if (!child) { crash_after = 1; _exit(invocation_recover("roots", "history")); }
    int status; require(waitpid(child, &status, 0) == child && WIFEXITED(status) && WEXITSTATUS(status) == 86, "fault reached first complete retirement");
    require(!invocation_recover("roots", "history"), "retry after killed recovery");
    require(!access("history/use.first/supervisor", F_OK) && !access("history/use.second/supervisor", F_OK), "complete history preserved");
    require(!invocation_recover("roots", "history"), "repeat empty recovery");
    record("roots/use.finishing");
    cleanup_race = 1;
    require(invocation_finish("roots/use.finishing"), "normal finish while recovery contends");
    require(access("history/use.finishing", F_OK) != 0 && errno == ENOENT, "no incomplete archive from normal cleanup");
    cleanup_race = 0;
    record("roots/use.first");
    require(invocation_recover("roots", "history") != 0 && !access("roots/use.first/supervisor", F_OK), "history collision never overwrites");
    require(!unlink("roots/use.first/supervisor") && !rmdir("roots/use.first"), "fixture collision removal");
    require(!invocation_contents(INVOCATION_MARKER "123\nextra\n", sizeof(INVOCATION_MARKER "123\nextra\n") - 1), "unknown fields rejected");
    require(!unlink("history/use.first/supervisor") && !rmdir("history/use.first") &&
        !unlink("history/use.second/supervisor") && !rmdir("history/use.second") &&
        !rmdir("roots") && !rmdir("history") && !chdir("/") && !rmdir(temporary), "fixture cleanup");
    puts("PASS invocation recovery interruption, complete retained records and exclusive history");
    return 0;
}
