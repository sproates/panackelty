/* Process-only adapter: preserve stdio, forward termination signals, and retain
 * the use lease unless waitpid establishes that the launched VM has exited. */
#define _POSIX_C_SOURCE 200809L
#define _DARWIN_C_SOURCE
#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/file.h>
#include <sys/stat.h>
#ifdef __linux__
#include <sys/syscall.h>
#endif
#include <sys/wait.h>
#include <unistd.h>
#include <time.h>
#include "invocation_lease.h"

static volatile sig_atomic_t child_pid;
static volatile sig_atomic_t interrupted;
static void forward_signal(int signal_number) {
    int saved = errno;
    interrupted = signal_number;
    if (child_pid > 0) (void)kill((pid_t)child_pid, signal_number);
    errno = saved;
}

static int runner_child(char **command, int output, int errors, int report, unsigned timeout) {
    int signals[] = { SIGHUP, SIGINT, SIGQUIT, SIGTERM };
    sigset_t blocked, original;
    sigemptyset(&blocked);
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) sigaddset(&blocked, signals[i]);
    if (sigprocmask(SIG_BLOCK, &blocked, &original) != 0) { perror("application runner signal mask"); return -1; }
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = forward_signal;
    sigemptyset(&action.sa_mask);
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
        if (sigaction(signals[i], &action, NULL) != 0) { perror("application runner signal handler"); return -1; }
    }
    struct timespec started = {0};
    if (timeout && clock_gettime(CLOCK_MONOTONIC, &started)) return -1;
    pid_t child = fork();
    if (child < 0) { perror("application runner fork"); return -1; }
    if (child == 0) {
        action.sa_handler = SIG_DFL;
        for (size_t i = 0; i < sizeof signals / sizeof signals[0]; ++i) {
            if (sigaction(signals[i], &action, NULL) != 0) _exit(126);
        }
        if (sigprocmask(SIG_SETMASK, &original, NULL) != 0) _exit(126);
        if ((output >= 0 && dup2(output, STDOUT_FILENO) < 0) ||
            (errors >= 0 && dup2(errors, STDERR_FILENO) < 0)) _exit(126);
        if (report >= 0 && fcntl(report, F_SETFD, 0) < 0) _exit(126);
        execv(command[0], command);
        perror("application runner exec");
        _exit(127);
    }
    child_pid = (sig_atomic_t)child;
    if (sigprocmask(SIG_SETMASK, &original, NULL) != 0) {
        (void)kill(child, SIGTERM);
        perror("application runner restore signal mask");
        return -1; /* Termination is uncertain: leave the lease. */
    }
    siginfo_t result;
    for (;;) {
        memset(&result, 0, sizeof result);
        if (waitid(P_PID, (id_t)child, &result, WEXITED | WNOWAIT | (timeout ? WNOHANG : 0)) < 0) {
            if (errno == EINTR) continue;
            perror("application runner wait"); return -1;
        }
        if (result.si_pid) break;
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now) || now.tv_sec - started.tv_sec >= (time_t)timeout) {
            (void)kill(child, SIGKILL); timeout = 0;
        } else {
            struct timespec pause = {.tv_sec=0, .tv_nsec=50000000};
            (void)nanosleep(&pause, NULL);
        }
    }
    /* Keep the exited child unreaped until forwarding is blocked, so a signal
     * cannot target an unrelated process that has reused its PID. */
    if (sigprocmask(SIG_BLOCK, &blocked, NULL) != 0) return -1;
    child_pid = 0;
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno == EINTR) continue;
        perror("application runner reap");
        return -1;
    }
    if (sigprocmask(SIG_SETMASK, &original, NULL) != 0) return -1;
    return status;
}

#include "runtime_diagnostics.h"

int main(int argc, char **argv) {
    if (argc >= 2 && !strcmp(argv[1], "--source-errors")) return runtime_diagnostics(argc - 2, argv + 2, argv[0]);
    if (argc == 2 && !strcmp(argv[1], "--invocation-capability")) return 0;
    if (argc == 3 && !strcmp(argv[1], "--finish-lease")) {
        if (invocation_finish(argv[2])) return 0;
        fputs("application runner: active or changed invocation record retained\n", stderr); return 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--lock-lease")) {
        if (invocation_lock_descriptor(argv[2])) return 0;
        fputs("application runner: invalid invocation lifetime lock\n", stderr); return 1;
    }
    if (argc == 3 && !strcmp(argv[1], "--recover-invocations")) {
        int parent = open(argv[2], O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        struct stat named, held;
        bool safe = parent >= 0 && !fstat(8, &held) && invocation_owned(&held, false) &&
            !fstatat(parent, ".admission-v3", &named, AT_SYMLINK_NOFOLLOW) &&
            named.st_dev == held.st_dev && named.st_ino == held.st_ino && !flock(8, LOCK_EX | LOCK_NB);
        const char *barriers[] = {".launch-lock-v3", ".manager-lock-v3", "migration-v3"};
        for (size_t i = 0; safe && i < sizeof barriers / sizeof barriers[0]; i++)
            if (!fstatat(parent, barriers[i], &named, AT_SYMLINK_NOFOLLOW) || errno != ENOENT) safe = false;
        if (parent >= 0) close(parent);
        if (!safe) { fputs("application runner: recovery requires exclusive admission and no maintenance or migration\n", stderr); return 1; }
        size_t size = strlen(argv[2]) + 32;
        char *roots = malloc(size), *history = malloc(size);
        if (!roots || !history) { free(roots); free(history); return 1; }
        snprintf(roots, size, "%s/roots-v3", argv[2]);
        snprintf(history, size, "%s/recovered-invocations", argv[2]);
        int result = invocation_recover(roots, history);
        free(roots); free(history); return result;
    }
    if (argc >= 5 && !strcmp(argv[1], "--project-exec")) {
        /* Persistent inode, ephemeral OS lock. Never unlink a lock file: another
         * process could already be waiting on that inode. Exec retains the lock. */
        int root = open(argv[2], O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        if (root < 0) { perror("project directory"); return 1; }
        int lock = openat(root, ".panack-project.lock", O_RDWR | O_CREAT | O_NOFOLLOW, 0600);
        struct stat held, named;
        if (lock < 0 || fstat(lock, &held) || !S_ISREG(held.st_mode) ||
            held.st_uid != getuid() || held.st_nlink != 1 || (held.st_mode & 0022) ||
            flock(lock, LOCK_EX | LOCK_NB) ||
            fstatat(root, ".panack-project.lock", &named, AT_SYMLINK_NOFOLLOW) ||
            named.st_dev != held.st_dev || named.st_ino != held.st_ino) {
            fputs("panack: project is busy or its coordination file is unsafe\n", stderr);
            if (lock >= 0) close(lock);
            close(root); return 1;
        }
        close(root);
        execv(argv[3], argv + 3);
        perror("project package tool"); close(lock); return 127;
    }
    if (argc == 4 && !strcmp(argv[1], "--publish-lock")) {
        struct stat source;
        if (lstat(argv[2], &source) != 0 || !S_ISDIR(source.st_mode) ||
            source.st_uid != getuid() || (source.st_mode & 0022) != 0) return 1;
        int result;
#ifdef __APPLE__
        result = renamex_np(argv[2], argv[3], RENAME_EXCL);
#elif defined(__linux__)
        result = (int)syscall(SYS_renameat2, AT_FDCWD, argv[2], AT_FDCWD, argv[3], 1 /* RENAME_NOREPLACE */);
#else
        errno = ENOTSUP; result = -1;
#endif
        if (result != 0) { perror("application runner lock publication"); return 1; }
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--lock-admission")) {
        /* The shell opens descriptor 8; flock belongs to that shared open-file
         * description and survives this helper's exit, but not the last close.
         * No pathname or environment string asserts that a lock is held. */
        struct stat opened, named;
        if (fstat(8, &opened) != 0 || lstat(argv[2], &named) != 0 ||
            !S_ISREG(opened.st_mode) || !S_ISREG(named.st_mode) ||
            opened.st_dev != named.st_dev || opened.st_ino != named.st_ino ||
            opened.st_uid != getuid() || opened.st_nlink != 1 ||
            (opened.st_mode & 0022) != 0 || flock(8, LOCK_EX | LOCK_NB) != 0) {
            fputs("application runner: entry or recovery admission unavailable\n", stderr);
            return 1;
        }
        return 0;
    }
    enum { LEGACY, PROTECTED, MAINTENANCE } mode = LEGACY;
    int first = 1;
    if (argc > 1 && !strcmp(argv[1], "--protected")) { mode = PROTECTED; first++; }
    else if (argc > 1 && !strcmp(argv[1], "--maintenance")) { mode = MAINTENANCE; first++; }
    if (argc < first + 2) { fputs("application runner: missing protection or command\n", stderr); return 2; }
    const char *protection = argv[first];
    bool lifetime = false;
    if (mode != MAINTENANCE) {
        int directory = open(protection, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        int record = directory < 0 ? -1 : openat(directory, "supervisor", O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
        char marker[sizeof INVOCATION_MARKER - 1];
        lifetime = record >= 0 && read(record, marker, sizeof marker) == (ssize_t)sizeof marker &&
            !memcmp(marker, INVOCATION_MARKER, sizeof marker);
        if (record >= 0) close(record);
        if (directory >= 0) close(directory);
        if (lifetime && !invocation_lock_descriptor(protection)) {
            fputs("application runner: missing inherited invocation protection\n", stderr); return 1;
        }
    }
    int status = runner_child(argv + first + 1, -1, -1, -1, 0);
    if (status < 0) return 1;
    /* A terminated shell may leave a foreground helper running. Protected entry
     * conservatively retains its root/locks on signals; never infer that all
     * runtime users stopped merely because the immediate child was reaped. */
    bool release_protection = mode == LEGACY ||
        (!interrupted && WIFEXITED(status) &&
         WEXITSTATUS(status) != 127 && WEXITSTATUS(status) != 126);
    if (lifetime && release_protection) {
        /* Close, never LOCK_UN: children share the same open description. */
        close(9);
        release_protection = invocation_finish(protection);
    }
    if (!release_protection) {
        fputs("application runner: interrupted or failed handoff; protection retained for recovery\n", stderr);
    } else if (lifetime) {
        /* The lock-held finish above already removed the marked record. */
    } else if (mode == MAINTENANCE) {
        size_t size = strlen(protection) + sizeof "/.manager-lock-v3";
        char *path = malloc(size);
        if (path == NULL) fputs("application runner: maintenance locks retained\n", stderr);
        else {
            (void)snprintf(path, size, "%s/.launch-lock-v3", protection);
            if (rmdir(path) != 0) fputs("application runner: maintenance locks retained\n", stderr);
            else {
                (void)snprintf(path, size, "%s/.manager-lock-v3", protection);
                if (rmdir(path) != 0) fputs("application runner: mutation lock retained\n", stderr);
            }
            free(path);
        }
    } else {
        size_t size = strlen(protection) + sizeof "/supervisor";
        char *record = malloc(size);
        if (record != NULL) {
            (void)snprintf(record, size, "%s/supervisor", protection);
            if (unlink(record) != 0 || rmdir(protection) != 0)
                fputs("application runner: could not release use lease\n", stderr);
            free(record);
        } else fputs("application runner: could not release use lease\n", stderr);
    }
    if (WIFEXITED(status)) return WEXITSTATUS(status);
    if (WIFSIGNALED(status)) return 128 + WTERMSIG(status);
    return 1;
}
