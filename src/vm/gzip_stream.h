#ifndef PANACKELTY_GZIP_STREAM_H
#define PANACKELTY_GZIP_STREAM_H
#include "vm.h"
Value *gzip_stream_call(VM *vm, const char *name, Value **arguments);
void gzip_owner_release(VMGzipStreams *owner);
Value *gzip_resource_call(VM *vm, const char *name, Value **arguments);
void gzip_stream_destroy(VM *vm);
VMSchemaHandle *gzip_value_contract(const Value *value);
Value *gzip_resource_checked(VM *vm, const char *name, Value **arguments, VMSchemaHandle *result);
void gzip_invalidate(VM *vm, const Value *value);
#endif
