#ifndef PANACKELTY_TEST_FAULT_INJECTION_H
#define PANACKELTY_TEST_FAULT_INJECTION_H

/* Force-included only in test objects, never in the shipped VM. */
#include "platform.h"

#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

void fault_reset(size_t allocation);
void fault_pause_writes(bool pause);
bool fault_write_paused(void);
int fault_fcntl(int fd, int command, ...);
void fault_pause_fstat(bool pause);
bool fault_fstat_paused(void);
void fault_pause_reads(bool pause);
bool fault_read_paused(void);
int fault_pthread_create(pthread_t *thread, const pthread_attr_t *attributes,
                         void *(*start)(void *), void *argument);
size_t fault_attempts(void);
size_t fault_live(void);
size_t fault_live_bytes(void);
size_t fault_peak_bytes(void);
bool fault_triggered(void);
void fault_syscall(const char *name, size_t occurrence, int error);
size_t fault_descriptors(void);
size_t fault_children(void);
void *fault_malloc(size_t size);
void *fault_calloc(size_t count, size_t size);
void *fault_realloc(void *pointer, size_t size);
void fault_free(void *pointer);
char *fault_strdup(const char *text);
int fault_clock_gettime(clockid_t clock, struct timespec *value);
/* Test-only frozen monotonic clock; zero restores the operating-system clock. */
void fault_monotonic_time(uint64_t nanoseconds);
void fault_monotonic_step(uint64_t nanoseconds);
int fault_pipe(int descriptors[2]);
pid_t fault_fork(void);
void fault_process_group(int mode);
int fault_setpgid(pid_t pid, pid_t group);
int fault_poll(struct pollfd *fds, nfds_t count, int timeout);
ssize_t fault_read(int fd, void *buffer, size_t count);
ssize_t fault_write(int fd, const void *buffer, size_t count);
int fault_nanosleep(const struct timespec *requested, struct timespec *remaining);
int fault_close(int fd);
int fault_socket(int domain, int type, int protocol);
int fault_accept(int fd, struct sockaddr *address, socklen_t *length);
int fault_bind(int fd, const struct sockaddr *address, socklen_t length);
int fault_listen(int fd, int backlog);
ssize_t fault_recv(int fd, void *data, size_t size, int flags);
ssize_t fault_send(int fd, const void *data, size_t size, int flags);
int fault_open(const char *path, int flags, ...);
int fault_fstat(int fd, struct stat *info);
int fault_ftruncate(int fd, off_t size);
pid_t fault_waitpid(pid_t child, int *status, int options);

#ifdef PANACK_TEST_INJECT
#define fcntl fault_fcntl
#define pthread_create fault_pthread_create
#define malloc fault_malloc
#define calloc fault_calloc
#define realloc fault_realloc
#define free fault_free
#define strdup fault_strdup
#define clock_gettime fault_clock_gettime
#define pipe fault_pipe
#define fork fault_fork
#define setpgid fault_setpgid
#define poll fault_poll
#define read fault_read
#define write fault_write
#define nanosleep fault_nanosleep
#define close fault_close
#define socket fault_socket
#define accept fault_accept
#define bind fault_bind
#define listen fault_listen
#define recv fault_recv
#define send fault_send
#define open fault_open
#define fstat fault_fstat
#define ftruncate fault_ftruncate
#define waitpid fault_waitpid
#endif
#endif
