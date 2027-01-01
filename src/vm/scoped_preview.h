#ifndef PANACKELTY_SCOPED_PREVIEW_H
#define PANACKELTY_SCOPED_PREVIEW_H
#include "value.h"
/* Allocation-free, bounded standard rendering for reserved failure storage.
 * Returns UTF-8 byte length; caller provides limit+1 bytes. */
size_t vm_scoped_preview(const Value *, char *, size_t, bool *);
#endif
