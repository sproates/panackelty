#include "platform.h"
#include "failure_report.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <openssl/evp.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(VM_FAILURE_FRAMES == 32, "failure report v1 supports 32 frames");

int vm_failure_report_descriptor(const char *text)
{
    unsigned fd = 0;
    if (!text || !*text) return -1;
    for (const char *p = text; *p; p++) {
        if (*p < '0' || *p > '9' || fd > ((unsigned)INT_MAX - 9) / 10) return -1;
        fd = fd * 10 + (unsigned)(*p - '0');
    }
    struct stat st;
    int flags = fcntl((int)fd, F_GETFD);
    int access = fcntl((int)fd, F_GETFL);
    if (fd < 3 || flags < 0 || access < 0 || (access & O_ACCMODE) == O_RDONLY ||
        fstat((int)fd, &st) || !S_ISREG(st.st_mode) || st.st_uid != getuid() ||
        st.st_nlink != 1 || (st.st_mode & 077) || st.st_size != 0 || lseek((int)fd, 0, SEEK_CUR) != 0 ||
        fcntl((int)fd, F_SETFD, flags | FD_CLOEXEC)) return -1;
    return (int)fd;
}

bool vm_failure_report_identity(const unsigned char *bytes, size_t length, unsigned char identity[32])
{
    unsigned size = 0;
    return EVP_Digest(bytes, length, identity, &size, EVP_sha256(), NULL) == 1 && size == 32;
}

bool vm_failure_report_write(int fd, const unsigned char identity[32], const VMFailure *failure)
{
    if (!failure || !failure->captured || failure->count > VM_FAILURE_FRAMES ||
        (failure->origin_available && !failure->count) ||
        (failure->truncated && failure->count != VM_FAILURE_FRAMES)) return false;
    unsigned char record[42 + VM_FAILURE_FRAMES * 8] = {0};
    memcpy(record, "PANFAIL1", 8);
    memcpy(record + 8, identity, 32);
    record[40] = (failure->origin_available ? 1 : 0) | (failure->truncated ? 2 : 0) |
                 (failure->nested_depth ? 4 : 0);
    record[41] = (unsigned char)failure->count;
    for (size_t i = 0; i < failure->count; i++) {
        size_t values[2] = {failure->frames[i].function, failure->frames[i].instruction};
        for (size_t j = 0; j < 2; j++) {
            if (values[j] > UINT32_MAX) return false;
            for (size_t byte = 0; byte < 4; byte++)
                record[42 + i * 8 + j * 4 + byte] = (unsigned char)(values[j] >> (byte * 8));
        }
    }
    size_t length = 42 + failure->count * 8, offset = 0;
    while (offset < length) {
        ssize_t n = write(fd, record + offset, length - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return false;
        offset += (size_t)n;
    }
    return true;
}
