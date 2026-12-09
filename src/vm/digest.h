#ifndef PANACKELTY_DIGEST_H
#define PANACKELTY_DIGEST_H
#include "vm.h"
Value *digest_call(VM *vm, const char *name, Value **arguments);
void digest_owner_release(VMDigests *owner);
Value *digest_resource_call(VM *vm, const char *name, Value **arguments);
Value *digest_hash_call(VM *vm, const char *name, Value **arguments);
void digest_destroy(VM *vm);
VMSchemaHandle *digest_value_contract(const Value *value);
Value *digest_resource_checked(VM *vm, const char *name, Value **arguments, VMSchemaHandle *result);
void digest_invalidate(VM *vm, const Value *value);
#endif
