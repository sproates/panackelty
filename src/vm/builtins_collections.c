#include "builtins_internal.h"
#include "value.h"

#include <stdlib.h>
#include <string.h>

/* Persistent collection operations retain children without mutating their inputs. */

Value *builtins_collections_call(VM *vm, const char *name, Value **a)
{
    if (!strcmp(name, "append")) {
        REQUIRE(a[0]->kind == V_ARRAY, "VM trap: append requires Array");
        return value_array_append(a[0], a[1]);
    }

    if (!strcmp(name, "map") || !strcmp(name, "set") || !strcmp(name, "bytes")) {
        return !strcmp(name, "bytes")
                   ? value_data(V_BYTES, NULL, 0)
                   : value_sequence(!strcmp(name, "map") ? V_MAP : V_SET, NULL, 0);
    }

    if (!strcmp(name, "map_keys")) {
        REQUIRE(a[0]->kind == V_MAP, "VM trap: map_keys requires Map");
        size_t count = a[0]->as.sequence.count / 2;
        if (!count) return value_sequence(V_ARRAY, NULL, 0);
        Value **items = malloc(count * sizeof(Value *));
        if (!items) return NULL;
        for (size_t i = 0; i < count; i++) items[i] = a[0]->as.sequence.items[i * 2];
        Value *result = value_sequence(V_ARRAY, items, count);
        free(items);
        return result;
    }

    if (!strcmp(name, "$method_has")) {

        REQUIRE(a[0]->kind == V_MAP || a[0]->kind == V_SET, "VM trap: has requires Map or Set");
    }

    if (!strcmp(name, "map_has") || !strcmp(name, "map_get") || !strcmp(name, "$method_get") ||
        (!strcmp(name, "$method_has") && a[0]->kind == V_MAP)) {
        REQUIRE(a[0]->kind == V_MAP, "VM trap: map operation requires Map");
        REQUIRE(!a[1]->key_forbidden, "VM trap: Map keys and Set elements cannot contain State cells or callables");
        size_t position = value_collection_find(a[0], a[1]);
        if (position == VALUE_COLLECTION_ERROR) return NULL;
        if (position != SIZE_MAX) {
            return !strcmp(name, "map_has") || !strcmp(name, "$method_has")
                       ? value_bool(true) : retain(a[0]->as.sequence.items[position + 1]);
        }
        if (!strcmp(name, "map_has") || !strcmp(name, "$method_has")) {
            return value_bool(false);
        }
        vm->error = "VM trap: map key was not found";
        vm->fault_kind = VM_FAULT_REQUEST;
        return NULL;
    }

    if (!strcmp(name, "map_put") || !strcmp(name, "$method_put")) {
        REQUIRE(a[0]->kind == V_MAP, "VM trap: map_put requires Map");
        REQUIRE(!a[1]->key_forbidden, "VM trap: Map keys and Set elements cannot contain State cells or callables");
        size_t old = a[0]->as.sequence.count, count = 0;
        Value **items = malloc((old + 2) * sizeof(Value *));
        if (!items) {
            return NULL;
        }
        for (size_t i = 0; i < old; i += 2) {
            ValueEquality equal = value_equal(a[0]->as.sequence.items[i], a[1]);
            if (equal == VALUE_EQUALITY_ERROR) { free(items); return NULL; }
            if (equal == VALUE_UNEQUAL) {
                items[count++] = a[0]->as.sequence.items[i];
                items[count++] = a[0]->as.sequence.items[i + 1];
            }
        }
        items[count++] = a[1];
        items[count++] = a[2];
        Value *v = value_sequence(V_MAP, items, count);
        free(items);
        return v;
    }

    if (!strcmp(name, "set_has") || !strcmp(name, "$method_has")) {
        REQUIRE(a[0]->kind == V_SET, "VM trap: set_has requires Set");
        REQUIRE(!a[1]->key_forbidden, "VM trap: Map keys and Set elements cannot contain State cells or callables");
        size_t position = value_collection_find(a[0], a[1]);
        if (position == VALUE_COLLECTION_ERROR) return NULL;
        return value_bool(position != SIZE_MAX);
    }

    if (!strcmp(name, "set_add") || !strcmp(name, "$method_add")) {
        REQUIRE(a[0]->kind == V_SET, "VM trap: set_add requires Set");
        REQUIRE(!a[1]->key_forbidden, "VM trap: Map keys and Set elements cannot contain State cells or callables");
        size_t n = a[0]->as.sequence.count;
        for (size_t i = 0; i < n; i++) {
            ValueEquality equal = value_equal(a[0]->as.sequence.items[i], a[1]);
            if (equal == VALUE_EQUALITY_ERROR) return NULL;
            if (equal == VALUE_EQUAL) {
                return retain(a[0]);
            }
        }
        Value **items = malloc((n + 1) * sizeof(Value *));
        if (!items) {
            return NULL;
        }
        memcpy(items, a[0]->as.sequence.items, n * sizeof(Value *));
        items[n] = a[1];
        Value *v = value_sequence(V_SET, items, n + 1);
        free(items);
        return v;
    }
    vm->error = "VM trap: unknown builtin";
    return NULL;
}
