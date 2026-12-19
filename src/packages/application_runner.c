/* Process-only adapter: preserve stdio, forward termination signals, and retain
 * the use lease unless waitpid establishes that the launched VM has exited. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static volatile sig_atomic_t child_pid;
static void forward_signal(int signal_number) {
    int saved = errno;
    if (child_pid > 0) (void)kill((pid_t)child_pid, signal_number);
    errno = saved;
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("application runner: missing lease or command\n", stderr); return 2; }
    int signals[] = { SIGHUP, SIGINT, SIGQUIT, SIGTERM };
    sigset_t blocked, original;
    sigemptyset(&blocked);
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) sigaddset(&blocked, signals[i]);
    if (sigprocmask(SIG_BLOCK, &blocked, &original) != 0) { perror("application runner signal mask"); return 1; }
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = forward_signal;
    sigemptyset(&action.sa_mask);
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
        if (sigaction(signals[i], &action, NULL) != 0) { perror("application runner signal handler"); return 1; }
    }
    pid_t child = fork();
    if (child < 0) { perror("application runner fork"); return 1; }
    if (child == 0) {
        action.sa_handler = SIG_DFL;
        for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
            if (sigaction(signals[i], &action, NULL) != 0) _exit(126);
        }
        if (sigprocmask(SIG_SETMASK, &original, NULL) != 0) _exit(126);
        execv(argv[2], argv + 2);
        perror("application runner exec");
        _exit(127);
    }
    child_pid = (sig_atomic_t)child;
    if (sigprocmask(SIG_SETMASK, &original, NULL) != 0) {
        (void)kill(child, SIGTERM);
        perror("application runner restore signal mask");
        return 1; /* Termination is uncertain: leave the lease. */
    }
    siginfo_t result;
    while (waitid(P_PID, (id_t)child, &result, WEXITED | WNOWAIT) < 0) {
        if (errno == EINTR) continue;
        perror("application runner wait");
        return 1;
    }
    /* Keep the exited child unreaped until forwarding is blocked, so a signal
     * cannot target an unrelated process that has reused its PID. */
    if (sigprocmask(SIG_BLOCK, &blocked, NULL) != 0) return 1;
    child_pid = 0;
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR) continue;
        perror("application runner reap");
        return 1;
    }
    size_t size = strlen(argv[1]) + sizeof "/supervisor";
    char *record = malloc(size);
    if (record != NULL) {
        (void)snprintf(record, size, "%s/supervisor", argv[1]);
        if (unlink(record) != 0 || rmdir(argv[1]) != 0)
            fputs("application runner: could not release use lease\n", stderr);
        free(record);
    } else fputs("application runner: could not release use lease\n", stderr);
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}
