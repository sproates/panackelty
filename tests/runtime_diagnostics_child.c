#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
int main(int argc, char **argv) {
    if (argc > 2 && !strcmp(argv[1], "--closed-diagnostics")) {
        int errors[2]; assert(!pipe(errors));
        pid_t child = fork(); assert(child >= 0);
        if (!child) {
            assert(dup2(errors[1], 2) == 2);
            close(errors[0]); close(errors[1]);
            execv(argv[2], argv + 2); _exit(127);
        }
        close(errors[1]);
        char ch; ssize_t size;
        do { size = read(errors[0], &ch, 1); } while (size == 1 && ch != '\n');
        close(errors[0]);
        int status; assert(waitpid(child, &status, 0) == child);
        assert(size == 1 && WIFEXITED(status) && WEXITSTATUS(status) == 1);
        return 0;
    }
    if (argc > 2 && !strcmp(argv[1], "--signal")) {
        int input[2], output[2]; assert(!pipe(input) && !pipe(output));
        pid_t child = fork(); assert(child >= 0);
        if (!child) {
            assert(dup2(input[0], 0) == 0 && dup2(output[1], 1) == 1);
            close(input[0]); close(input[1]); close(output[0]); close(output[1]);
            execv(argv[2], argv + 2); _exit(127);
        }
        close(input[0]); close(output[1]);
        struct pollfd ready = {.fd=output[0],.events=POLLIN};
        int polled = poll(&ready, 1, 20000);
        if (polled != 1) { kill(child, SIGKILL); waitpid(child, NULL, 0); return 1; }
        char text[64]; ssize_t size = read(output[0], text, sizeof text);
        kill(child, SIGTERM);
        int status; assert(waitpid(child, &status, 0) == child);
        close(input[1]); close(output[0]);
        assert(size >= 5 && !memcmp(text, "ready", 5));
        assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGTERM);
        return 0;
    }
    struct stat st;
    for (int fd = 3; fd < 256; fd++) if (!fstat(fd, &st) && S_ISREG(st.st_mode)) return 99;
    return 0;
}
