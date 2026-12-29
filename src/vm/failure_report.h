#ifndef PANACKELTY_FAILURE_REPORT_H
#define PANACKELTY_FAILURE_REPORT_H
#include "vm.h"
/* Private invocation channel, not an executable bytecode extension. */
int vm_failure_report_descriptor(const char *text);
bool vm_failure_report_identity(const unsigned char *bytes, size_t length, unsigned char identity[32]);
bool vm_failure_report_write(int fd, const unsigned char identity[32], const VMFailure *failure);
#endif
