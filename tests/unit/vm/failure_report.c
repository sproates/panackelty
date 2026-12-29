#include "platform.h"
#include "failure_report.h"
#include <assert.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

int main(void) {
    char path[] = "/tmp/panack-failure-report.XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 3);
    char name[32]; snprintf(name, sizeof name, "%d", fd);
    assert(vm_failure_report_descriptor(name) == fd);
    assert(fcntl(fd, F_GETFD) & FD_CLOEXEC);
    assert(vm_failure_report_descriptor("2") < 0);
    assert(vm_failure_report_descriptor("99999999999999999") < 0);
    assert(vm_failure_report_descriptor("-1") < 0);
    assert(vm_failure_report_descriptor("3x") < 0);
    assert(fchmod(fd, 0644) == 0);
    assert(vm_failure_report_descriptor(name) < 0);
    assert(fchmod(fd, 0600) == 0);
    unsigned char identity[32];
    assert(vm_failure_report_identity((const unsigned char *)"abc", 3, identity));
    const unsigned char expected[32] = {0xba,0x78,0x16,0xbf,0x8f,0x01,0xcf,0xea,0x41,0x41,0x40,0xde,0x5d,0xae,0x22,0x23,0xb0,0x03,0x61,0xa3,0x96,0x17,0x7a,0x9c,0xb4,0x10,0xff,0x61,0xf2,0x00,0x15,0xad};
    assert(!memcmp(identity, expected, 32));
    VMFailure failure = {.captured=true, .origin_available=true, .truncated=false, .nested_depth=2, .count=2,
        .frames={{.function=3,.instruction=4},{.function=UINT32_MAX,.instruction=258}}};
    assert(vm_failure_report_write(fd, identity, &failure));
    unsigned char data[299];
    assert(lseek(fd, 0, SEEK_SET) == 0);
    assert(read(fd, data, sizeof data) == 58);
    assert(!memcmp(data, "PANFAIL1", 8) && !memcmp(data+8, expected, 32));
    assert(data[40] == 5 && data[41] == 2 && data[42] == 3 && data[46] == 4);
    assert(data[50] == 255 && data[53] == 255 && data[54] == 2 && data[55] == 1);
    assert(vm_failure_report_descriptor(name) < 0); /* No second terminal record. */
    failure.count = 33; assert(!vm_failure_report_write(fd, identity, &failure));
    failure.count = 0; failure.captured = false; assert(!vm_failure_report_write(fd, identity, &failure));
    close(fd); unlink(path);
    puts("Private failure channel: ownership, close-on-exec, encoding, artifact identity and bounds passed.");
    return 0;
}
