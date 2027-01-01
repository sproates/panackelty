#include "filesystem_stage.h"
#include "http_transport.h"
#include "digest.h"
#include "gzip_stream.h"
#include "value.h"
#include "schema.h"
#include "snapshot.h"

#include "numeric.h"
#include "http_state.h"

#include <stdlib.h>
#include <string.h>

/* Reference-counted values. Constructors return one owned reference unless documented otherwise. */

/* At most two array views share append storage: a prefix and its one-element
 * extension. A further append forks until one view dies. This bounds retention
 * and lets dropping an extension promptly release its otherwise hidden child.
 */
struct ArrayStorage {
    size_t refs, count, capacity;
    bool sealed;
    Value **items;
};

static Value *allocate_value(ValueKind kind, bool extended)
{
    Value *v = calloc(1, extended ? sizeof(ExtendedValue) : sizeof(Value));
    if (v) {
        v->extended = extended;
        v->refs = 1;
        v->kind = kind;
        v->key_forbidden = kind == V_STATE || kind == V_CLOSURE || kind == V_WORKER_ENDPOINT || kind == V_SCOPED;
        v->worker_endpoint_contained = kind == V_WORKER_ENDPOINT || kind == V_SCOPED;
    }
    return v;
}

Value *value_new(ValueKind kind)
{
    return allocate_value(kind, false);
}

Value *value_new_extended(ValueKind kind)
{
    return allocate_value(kind, true);
}

Value *retain(Value *v)
{
    if (v && v->refs != SIZE_MAX) {
        v->refs++;
    }
    return v;
}

/* Dead values provide their own worklist storage: cleanup must work even when
 * allocation has failed. Host-owner cleanup can call release again; it joins
 * this thread's drain rather than nesting another C traversal. No live value
 * uses release_next, and independent VM threads do not share a drain. */
static _Thread_local Value *release_pending;
static _Thread_local bool release_draining;

static void release_contents(Value *v);

void release(Value *v)
{
    if (!v || v->refs == SIZE_MAX || --v->refs) {
        return;
    }
    v->release_next = release_pending;
    release_pending = v;
    if (release_draining) return;
    release_draining = true;
    while (release_pending) {
        Value *dead = release_pending;
        release_pending = dead->release_next;
        release_contents(dead);
        ExtendedValue *full = value_extended(dead);
        if (full) {
            if (full->schema_type) vm_schema_value_release(full->schema_type);
            if (full->snapshot) vm_snapshot_value_release(full->snapshot);
        }
        free(dead);
    }
    release_draining = false;
}

static void release_contents(Value *v)
{
    switch (v->kind) {
    case V_STATE:
        release(v->as.state.payload);
        break;
    case V_SHA256_CONTEXT:
        digest_owner_release(v->as.sha256.owner);
        break;
    case V_GZIP_DECODER:
        gzip_owner_release(v->as.gzip.owner);
        break;
    case V_HTTP_STREAM:
        http_stream_owner_release(v->as.http_stream.owner);
        break;
    case V_DIRECTORY_STAGE:
        filesystem_stage_owner_release(v->as.directory_stage.owner);
        break;
    case V_HTTP_CONNECTION:
        http_connection_free(v->as.http_connection);
        break;
    case V_HTTP_STATE:
        http_state_free(v->as.http_state);
        break;
    case V_HTTP_WRITER:
        http_writer_free(v->as.http_writer);
        break;
    case V_NAT:
    case V_INT:
    case V_DURATION:
    case V_INSTANT:
        pn_big_free(&v->as.integer);
        break;
    case V_RAT:
        pn_big_free(&v->as.rational.numerator);
        pn_big_free(&v->as.rational.denominator);
        break;
    case V_DEC:
        pn_big_free(&v->as.decimal.coefficient);
        break;
    case V_STR:
    case V_BYTES:
    case V_PATH:
        free(v->as.bytes.data);
        break;
    case V_RANGE:
        pn_big_free(&v->as.range.start);
        pn_big_free(&v->as.range.end);
        break;
    case V_ARRAY:
    case V_MAP:
    case V_SET:
        if (v->as.sequence.index) free(v->as.sequence.index);
        if (v->as.sequence.storage) {
            ArrayStorage *storage = v->as.sequence.storage;
            if (--storage->refs == 0) {
                for (size_t i = 0; i < storage->count; i++) {
                    release(storage->items[i]);
                }
                free(storage->items);
                free(storage);
            } else if (v->as.sequence.count == storage->count) {
                /* Only the shorter view survives; discard the hidden suffix. */
                release(storage->items[--storage->count]);
                storage->items[storage->count] = NULL;
            }
            break;
        }
        for (size_t i = 0; i < v->as.sequence.count; i++) {
            release(v->as.sequence.items[i]);
        }
        free(v->as.sequence.items);
        break;
    case V_RECORD:
    case V_VARIANT:
    case V_CLOSURE:
        if (v->kind == V_CLOSURE && v->as.named.schema_call) {
            vm_schema_call_release(v->as.named.schema_call);
        }
        for (size_t i = 0; i < v->as.named.count; i++) {
            if (!v->named_packed) free(v->as.named.names ? v->as.named.names[i] : NULL);
            release(v->as.named.values ? v->as.named.values[i] : NULL);
        }
        if (!v->named_packed) {
            free(v->as.named.name);
            free(v->as.named.names);
            free(v->as.named.values);
        }
        break;
    case V_ITER:
        release(v->as.iterator.iterable);
        pn_big_free(&v->as.iterator.cursor);
        break;
    default:
        break;
    }
}

/* Immortal immutable values: retain/release never write their reference counts. */
static Value boolean_values[2] = {
    {.refs = SIZE_MAX, .kind = V_BOOL, .as.boolean = false},
    {.refs = SIZE_MAX, .kind = V_BOOL, .as.boolean = true},
};

Value *value_bool(bool value)
{
    return &boolean_values[value ? 1 : 0];
}

static Value unit_value = {.refs = SIZE_MAX, .kind = V_UNIT};
static Value void_value = {.refs = SIZE_MAX, .kind = V_VOID};

Value *value_unit(void)
{
    return &unit_value;
}

Value *value_void(void)
{
    return &void_value;
}

Value *value_big(ValueKind kind, const PnBigInt *number)
{
    Value *v = value_new(kind);
    if (!v) {
        return NULL;
    }
    if (!pn_big_copy(&v->as.integer, number)) {
        free(v);
        return NULL;
    }
    return v;
}

Value *value_size(size_t number)
{
    PnBigInt n;
    if (!pn_big_from_u64(&n, number)) {
        return NULL;
    }
    Value *v = value_big(V_NAT, &n);
    pn_big_free(&n);
    return v;
}

Value *value_data(ValueKind kind, const uint8_t *data, size_t length)
{
    return value_data_join(kind, data, length, NULL, 0);
}

static Value *allocate_data_join(ValueKind kind, const uint8_t *left, size_t left_length,
                                 const uint8_t *right, size_t right_length)
{
    if (left_length == SIZE_MAX || right_length > SIZE_MAX - left_length - 1) {
        return NULL;
    }
    size_t length = left_length + right_length;
    Value *v = value_new(kind);
    if (!v) {
        return NULL;
    }
    v->as.bytes.data = malloc(length + 1);
    if (!v->as.bytes.data) {
        free(v);
        return NULL;
    }
    if (left_length) {
        memcpy(v->as.bytes.data, left, left_length);
    }
    if (right_length) {
        memcpy(v->as.bytes.data + left_length, right, right_length);
    }
    v->as.bytes.data[length] = 0;
    v->as.bytes.length = length;
    return v;
}

Value *value_data_join(ValueKind kind, const uint8_t *left, size_t left_length,
                      const uint8_t *right, size_t right_length)
{
    Value *v = allocate_data_join(kind, left, left_length, right, right_length);
    if (!v) return NULL;
    if (kind == V_STR) {
        const uint8_t *data = v->as.bytes.data;
        v->as.bytes.ascii = true;
        for (size_t i = 0; i < v->as.bytes.length; i++) {
            if ((data[i] & 0xc0) != 0x80) {
                v->as.bytes.characters++;
            }
            if (data[i] >= 0x80) {
                v->as.bytes.ascii = false;
            }
        }
    }
    return v;
}

Value *value_string_concat(const Value *left, const Value *right)
{
    Value *v = allocate_data_join(V_STR, left->as.bytes.data, left->as.bytes.length,
                                  right->as.bytes.data, right->as.bytes.length);
    if (!v) return NULL;
    /* Valid string character counts cannot exceed the checked byte lengths. */
    v->as.bytes.characters = left->as.bytes.characters + right->as.bytes.characters;
    v->as.bytes.ascii = left->as.bytes.ascii && right->as.bytes.ascii;
    return v;
}

static bool checked_nominal(const Value *value)
{
    return value && (value->kind == V_RECORD || value->kind == V_VARIANT) && value_schema(value);
}

static bool same_nominal(const Value *left, const Value *right)
{
    return checked_nominal(left) && checked_nominal(right) &&
        left->kind == right->kind && value_schema(left) == value_schema(right);
}

Value *value_array_concat(const Value *left, const Value *right)
{
    size_t n = left->as.sequence.count, m = right->as.sequence.count;
    if (m > SIZE_MAX - n || n + m > SIZE_MAX / sizeof(Value *)) {
        return NULL;
    }
    Value *v = value_new(V_ARRAY);
    if (!v) {
        return NULL;
    }
    v->as.sequence.items = calloc(n + m, sizeof(Value *));
    if (n + m && !v->as.sequence.items) {
        free(v);
        return NULL;
    }
    v->key_forbidden = left->key_forbidden || right->key_forbidden;
    v->worker_endpoint_contained =
        left->worker_endpoint_contained || right->worker_endpoint_contained;
    v->as.sequence.count = n + m;
    v->as.sequence.uniform_nominal = !n ? right->as.sequence.uniform_nominal :
        !m ? left->as.sequence.uniform_nominal :
        left->as.sequence.uniform_nominal && right->as.sequence.uniform_nominal &&
        same_nominal(left->as.sequence.items[0], right->as.sequence.items[0]);
    for (size_t i = 0; i < n; i++) {
        v->as.sequence.items[i] = retain(left->as.sequence.items[i]);
    }
    for (size_t i = 0; i < m; i++) {
        v->as.sequence.items[n + i] = retain(right->as.sequence.items[i]);
    }
    return v;
}

Value *value_sequence(ValueKind kind, Value **items, size_t count)
{
    Value *v = value_new(kind);
    if (!v) {
        return NULL;
    }
    v->as.sequence.items = calloc(count, sizeof(Value *));
    if (count && !v->as.sequence.items) {
        free(v);
        return NULL;
    }
    v->as.sequence.count = count;
    v->as.sequence.uniform_nominal = kind == V_ARRAY && count && checked_nominal(items[0]);
    for (size_t i = 0; i < count; i++) {
        v->as.sequence.uniform_nominal = v->as.sequence.uniform_nominal && same_nominal(items[0], items[i]);
        v->as.sequence.items[i] = retain(items[i]);
        v->key_forbidden = v->key_forbidden || !items[i] || items[i]->key_forbidden;
        v->worker_endpoint_contained =
            v->worker_endpoint_contained || !items[i] || items[i]->worker_endpoint_contained;
    }
    return v;
}

/* Follow ownership edges, including a shared view's hidden suffix. Sharing is
 * safe only when the appended item cannot retain this backing store. Bound the
 * traversal so deep or wide values conservatively copy without unbounded work.
 */
static bool append_independent(const Value *item, const ArrayStorage *target, size_t *budget)
{
    if (*budget == 0) {
        return false;
    }
    --*budget;
    switch (item->kind) {
    case V_HTTP_CONNECTION:
    case V_HTTP_STATE:
    case V_HTTP_WRITER:
        /* Opaque resources can retain container values; do not share append
         * storage across an ownership boundary we cannot inspect here. */
        return false;
    case V_ARRAY:
    case V_MAP:
    case V_SET: {
        const ArrayStorage *storage = item->as.sequence.storage;
        if (storage == target) {
            return false;
        }
        size_t count = storage ? storage->count : item->as.sequence.count;
        for (size_t i = 0; i < count; i++) {
            if (!append_independent(item->as.sequence.items[i], target, budget)) {
                return false;
            }
        }
        return true;
    }
    case V_STATE:
        /* The payload may own the target storage. Never append a mutable
         * capability into shared storage reachable through that capability. */
        return false;
    case V_ITER:
        return append_independent(item->as.iterator.iterable, target, budget);
    case V_RECORD:
    case V_VARIANT:
    case V_CLOSURE:
        for (size_t i = 0; i < item->as.named.count; i++) {
            if (!append_independent(item->as.named.values[i], target, budget)) {
                return false;
            }
        }
        return true;
    default:
        return true;
    }
}

Value *value_array_append(Value *array, Value *item)
{
    size_t count = array->as.sequence.count;
    size_t limit = SIZE_MAX / sizeof(Value *);
    if (count >= limit) {
        return NULL;
    }
    Value *result = value_new(V_ARRAY);
    if (!result) {
        return NULL;
    }
    ArrayStorage *storage = array->as.sequence.storage;
    size_t budget = 64;
    if (storage && !storage->sealed && storage->refs == 1 && count < storage->capacity &&
        append_independent(item, storage, &budget)) {
        /* Allocate the result before changing storage: OOM leaves inputs intact. */
        storage->items[count] = retain(item);
        storage->count = count + 1;
        storage->refs++;
    } else {
        storage = calloc(1, sizeof(*storage));
        if (!storage) {
            free(result);
            return NULL;
        }
        size_t capacity = count < 8 ? 8 : count <= limit / 2 ? count * 2 : limit;
        storage->items = malloc(capacity * sizeof(Value *));
        if (!storage->items) {
            free(storage);
            free(result);
            return NULL;
        }
        storage->refs = 1;
        storage->count = count + 1;
        storage->capacity = capacity;
        for (size_t i = 0; i < count; i++) {
            storage->items[i] = retain(array->as.sequence.items[i]);
        }
        storage->items[count] = retain(item);
    }
    result->key_forbidden = array->key_forbidden || item->key_forbidden;
    result->worker_endpoint_contained =
        array->worker_endpoint_contained || item->worker_endpoint_contained;
    result->as.sequence.count = count + 1;
    result->as.sequence.uniform_nominal = !count ? checked_nominal(item) :
        array->as.sequence.uniform_nominal && same_nominal(array->as.sequence.items[0], item);
    result->as.sequence.items = storage->items;
    result->as.sequence.storage = storage;
    return result;
}

struct CollectionIndex {
    size_t capacity;
    size_t positions[]; /* Slot position plus one; zero denotes an empty bucket. */
};

static uint64_t collection_hash_byte(uint64_t hash, uint8_t byte)
{
    return (hash ^ byte) * UINT64_C(1099511628211);
}

/* Only hash domains whose representation agrees with value_equal. */
static bool collection_hash(const Value *key, uint64_t *hash)
{
    uint64_t h = collection_hash_byte(UINT64_C(14695981039346656037), (uint8_t)key->kind);
    switch (key->kind) {
    case V_STR:
    case V_BYTES:
    case V_PATH:
        for (size_t i = 0; i < key->as.bytes.length; i++) h = collection_hash_byte(h, key->as.bytes.data[i]);
        break;
    case V_NAT:
    case V_INT:
    case V_DURATION:
    case V_INSTANT:
        h = collection_hash_byte(h, (uint8_t)key->as.integer.sign);
        for (size_t i = 0; i < key->as.integer.len; i++) {
            uint32_t limb = key->as.integer.limbs[i];
            for (size_t j = 0; j < 4; j++) h = collection_hash_byte(h, (uint8_t)(limb >> (8 * j)));
        }
        break;
    case V_BOOL:
        h = collection_hash_byte(h, key->as.boolean);
        break;
    case V_UNIT:
    case V_VOID:
        break;
    default:
        return false;
    }
    *hash = h;
    return true;
}

static CollectionIndex *collection_index_build(const Value *collection, size_t stride)
{
    size_t entries = collection->as.sequence.count / stride;
    if (entries > SIZE_MAX / 2) return NULL;
    size_t capacity = 1;
    while (capacity < entries * 2) {
        if (capacity > SIZE_MAX / 2) return NULL;
        capacity *= 2;
    }
    if (capacity > (SIZE_MAX - sizeof(CollectionIndex)) / sizeof(size_t)) return NULL;
    CollectionIndex *index = calloc(1, sizeof(*index) + capacity * sizeof(size_t));
    if (!index) return NULL;
    index->capacity = capacity;
    for (size_t i = 0; i < collection->as.sequence.count; i += stride) {
        Value *key = collection->as.sequence.items[i];
        uint64_t hash;
        if (!collection_hash(key, &hash)) {
            free(index);
            return NULL;
        }
        size_t bucket = (size_t)hash & (capacity - 1);
        while (index->positions[bucket]) {
            size_t prior = index->positions[bucket] - 1;
            if (value_equal(collection->as.sequence.items[prior], key) == VALUE_EQUAL) break;
            bucket = (bucket + 1) & (capacity - 1);
        }
        /* Preserve last map binding and first set occurrence, even in native fixtures. */
        if (stride == 2 || !index->positions[bucket]) index->positions[bucket] = i + 1;
    }
    return index;
}

size_t value_collection_find(Value *collection, const Value *key)
{
    Sequence *sequence = &collection->as.sequence;
    size_t stride = collection->kind == V_MAP ? 2 : 1;
    /* Trial thresholds: avoid allocating for small or briefly queried values. */
    if (!value_snapshot(collection) && !sequence->index && sequence->count / stride >= 32 && sequence->lookup_count != SIZE_MAX) {
        if (++sequence->lookup_count >= 8) {
            sequence->index = collection_index_build(collection, stride);
            if (!sequence->index) sequence->lookup_count = SIZE_MAX;
        }
    }
    uint64_t hash;
    if (sequence->index && collection_hash(key, &hash)) {
        CollectionIndex *index = sequence->index;
        size_t bucket = (size_t)hash & (index->capacity - 1);
        while (index->positions[bucket]) {
            size_t position = index->positions[bucket] - 1;
            if (value_equal(sequence->items[position], key) == VALUE_EQUAL) return position;
            bucket = (bucket + 1) & (index->capacity - 1);
        }
        return SIZE_MAX;
    }
    if (stride == 2) {
        for (size_t i = sequence->count; i >= 2; i -= 2) {
            ValueEquality equal = value_equal(sequence->items[i - 2], key);
            if (equal == VALUE_EQUALITY_ERROR) return VALUE_COLLECTION_ERROR;
            if (equal == VALUE_EQUAL) return i - 2;
        }
    } else {
        for (size_t i = 0; i < sequence->count; i++) {
            ValueEquality equal = value_equal(sequence->items[i], key);
            if (equal == VALUE_EQUALITY_ERROR) return VALUE_COLLECTION_ERROR;
            if (equal == VALUE_EQUAL) return i;
        }
    }
    return SIZE_MAX;
}

typedef struct {
    Value *const *left;
    Value *const *right;
    size_t count, next;
} EqualityFrame;

/* Values are borrowed throughout. State/resources retain identity semantics;
 * no traversal mutates a value or recursively consumes the native stack. */
ValueEquality value_equal(const Value *a, const Value *b)
{
    if ((a && a->worker_endpoint_contained) || (b && b->worker_endpoint_contained)) {
        return VALUE_EQUALITY_ERROR;
    }
    EqualityFrame inline_frames[32], *frames = inline_frames;
    size_t used = 0, capacity = 32;
    ValueEquality result = VALUE_EQUAL;
    for (;;) {
        Value *const *left = NULL, *const *right = NULL;
        size_t count = 0;
        if (a == b) goto advance;
        if (a->kind != b->kind) { result = VALUE_UNEQUAL; break; }
        switch (a->kind) {
        case V_NAT: case V_INT: case V_DURATION: case V_INSTANT:
            result = pn_big_compare(&a->as.integer, &b->as.integer) == 0;
            break;
        case V_RAT:
            result = pn_big_compare(&a->as.rational.numerator, &b->as.rational.numerator) == 0 &&
                     pn_big_compare(&a->as.rational.denominator, &b->as.rational.denominator) == 0;
            break;
        case V_DEC:
            result = decimal_compare(&a->as.decimal, &b->as.decimal) == 0;
            break;
        case V_STR: case V_BYTES: case V_PATH:
            result = a->as.bytes.length == b->as.bytes.length &&
                     !memcmp(a->as.bytes.data, b->as.bytes.data, a->as.bytes.length);
            break;
        case V_BOOL:
            result = a->as.boolean == b->as.boolean;
            break;
        case V_UNIT: case V_VOID:
            break;
        case V_ARRAY: case V_SET: case V_MAP:
            result = a->as.sequence.count == b->as.sequence.count;
            count = a->as.sequence.count;
            left = a->as.sequence.items; right = b->as.sequence.items;
            break;
        case V_RECORD: case V_VARIANT: case V_CLOSURE:
            result = !strcmp(a->as.named.name, b->as.named.name) && a->as.named.count == b->as.named.count;
            count = a->as.named.count;
            left = a->as.named.values; right = b->as.named.values;
            break;
        default:
            result = VALUE_UNEQUAL; /* Distinct identity-bearing values. */
            break;
        }
        if (result == VALUE_UNEQUAL) break;
        if (count) {
            if (used == capacity) {
                if (capacity > SIZE_MAX / 2 / sizeof(*frames)) { result = VALUE_EQUALITY_ERROR; break; }
                size_t next_capacity = capacity * 2;
                EqualityFrame *next = malloc(next_capacity * sizeof(*next));
                if (!next) { result = VALUE_EQUALITY_ERROR; break; }
                memcpy(next, frames, used * sizeof(*next));
                if (frames != inline_frames) free(frames);
                frames = next; capacity = next_capacity;
            }
            frames[used++] = (EqualityFrame){left, right, count, 1};
            a = left[0]; b = right[0];
            continue;
        }
advance:
        while (used && frames[used - 1].next == frames[used - 1].count) used--;
        if (!used) break;
        EqualityFrame *frame = &frames[used - 1];
        a = frame->left[frame->next]; b = frame->right[frame->next++];
    }
    if (frames != inline_frames) free(frames);
    return result;
}

char *copy_text(const char *text_value)
{
    size_t n = strlen(text_value);
    char *copy = malloc(n + 1);
    if (copy) {
        memcpy(copy, text_value, n + 1);
    }
    return copy;
}

bool value_index(const Value *v, size_t *index)
{
    return v->kind == V_NAT && pn_big_fits_size(&v->as.integer, index);
}

/* The value, pointer arrays and copied names share one owned allocation.
 * Publish children only after the checked layout and allocation succeed. */
static Value *allocate_named(ValueKind kind, const char *name, char **names, Value **values, size_t count,
                             bool extended)
{
    if (!name || (count && (!values || (kind == V_RECORD && !names))) ||
        count > SIZE_MAX / sizeof(Value *)) return NULL;
    size_t value_bytes = count * sizeof(Value *), names_offset = value_bytes;
    size_t names_bytes = 0;
    if (kind == V_RECORD) {
        size_t padding = (_Alignof(char *) - names_offset % _Alignof(char *)) % _Alignof(char *);
        if (padding > SIZE_MAX - names_offset || count > SIZE_MAX / sizeof(char *)) return NULL;
        names_offset += padding;
        names_bytes = count * sizeof(char *);
    }
    if (names_bytes > SIZE_MAX - names_offset) return NULL;
    size_t text_offset = names_offset + names_bytes, bytes = text_offset;
    size_t name_length = strlen(name);
    if (name_length == SIZE_MAX || name_length + 1 > SIZE_MAX - bytes) return NULL;
    bytes += name_length + 1;
    if (kind == V_RECORD) for (size_t i = 0; i < count; i++) {
        if (!names[i]) return NULL;
        size_t length = strlen(names[i]);
        if (length == SIZE_MAX || length + 1 > SIZE_MAX - bytes) return NULL;
        bytes += length + 1;
    }
    size_t header = extended ? sizeof(ExtendedValue) : sizeof(Value);
    if (bytes > SIZE_MAX - header) return NULL;
    Value *v = malloc(header + bytes);
    if (!v) return NULL;
    *v = (Value){.refs = 1, .kind = kind, .named_packed = true, .extended = extended,
                 .key_forbidden = kind == V_STATE || kind == V_CLOSURE || kind == V_WORKER_ENDPOINT || kind == V_SCOPED,
                 .worker_endpoint_contained = kind == V_WORKER_ENDPOINT || kind == V_SCOPED, .as.named = {0}};
    if (extended) {
        ExtendedValue *full = value_extended(v);
        full->schema_type = NULL;
        full->snapshot = NULL;
    }
    unsigned char *storage = (unsigned char *)v + header;
    v->as.named.values = (Value **)storage;
    v->as.named.names = kind == V_RECORD ? (char **)(storage + names_offset) : NULL;
    char *text = (char *)storage + text_offset;
    v->as.named.name = text;
    memcpy(text, name, name_length + 1);
    text += name_length + 1;
    for (size_t i = 0; i < count; i++) {
        if (kind == V_RECORD) {
            size_t length = strlen(names[i]) + 1;
            v->as.named.names[i] = text;
            memcpy(text, names[i], length);
            text += length;
        }
        v->as.named.values[i] = retain(values[i]);
        v->as.named.count++;
        v->key_forbidden = v->key_forbidden || !values[i] || values[i]->key_forbidden;
        v->worker_endpoint_contained =
            v->worker_endpoint_contained || !values[i] || values[i]->worker_endpoint_contained;
    }
    return v;
}

Value *named_value(ValueKind kind, const char *name, char **names, Value **values, size_t count)
{
    return allocate_named(kind, name, names, values, count, false);
}

Value *extended_named_value(ValueKind kind, const char *name, char **names, Value **values, size_t count)
{
    return allocate_named(kind, name, names, values, count, true);
}

/* A worklist and pointer set visit shared value graphs once, without recursive
 * C stack growth or a new language nesting limit. Capturing a shared array view
 * also retains its hidden suffix, so eligibility follows that ownership edge. */
typedef struct {
    const Value **slots, **queue;
    size_t capacity, count;
} CaptureWalk;

static size_t capture_slot(const Value *value, size_t capacity)
{
    uintptr_t bits = (uintptr_t)value;
    bits ^= bits >> 17;
    bits ^= bits >> 9;
    return (size_t)(bits >> 3) & (capacity - 1);
}

static bool capture_enqueue(CaptureWalk *walk, const Value *value)
{
    if (!walk->capacity || walk->count >= walk->capacity / 2) {
        size_t capacity = walk->capacity ? walk->capacity * 2 : 32;
        if (capacity < walk->capacity || capacity > SIZE_MAX / sizeof(Value *)) return false;
        const Value **slots = calloc(capacity, sizeof(*slots));
        const Value **queue = malloc(capacity * sizeof(*queue));
        if (!slots || !queue) { free(slots); free(queue); return false; }
        for (size_t i = 0; i < walk->count; i++) {
            const Value *item = walk->queue[i];
            size_t slot = capture_slot(item, capacity);
            while (slots[slot]) slot = (slot + 1) & (capacity - 1);
            slots[slot] = item;
            queue[i] = item;
        }
        free(walk->slots);
        free(walk->queue);
        walk->slots = slots;
        walk->queue = queue;
        walk->capacity = capacity;
    }
    size_t slot = capture_slot(value, walk->capacity);
    while (walk->slots[slot]) {
        if (walk->slots[slot] == value) return true;
        slot = (slot + 1) & (walk->capacity - 1);
    }
    walk->slots[slot] = value;
    walk->queue[walk->count++] = value;
    return true;
}

static CaptureCheck value_graph_check(Value *const *values, size_t count, bool state_payload)
{
    CaptureWalk walk = {0};
    CaptureCheck status = CAPTURE_ALLOWED;
    if (count && !values) return CAPTURE_REJECTED;
    for (size_t i = 0; i < count; i++) {
        if (!values[i]) { status = CAPTURE_REJECTED; goto done; }
        if (!capture_enqueue(&walk, values[i])) { status = CAPTURE_OUT_OF_MEMORY; goto done; }
    }
    for (size_t cursor = 0; cursor < walk.count; cursor++) {
        const Value *value = walk.queue[cursor];
        Value **children = NULL;
        size_t child_count = 0;
        switch (value->kind) {
        case V_PATH: case V_DURATION: case V_INSTANT: case V_RAT: case V_UNIT:
        case V_NAT: case V_INT: case V_DEC: case V_STR: case V_BOOL:
        case V_RANGE: case V_BYTES:
            break;
        case V_ARRAY: case V_MAP: case V_SET:
            children = value->as.sequence.items;
            child_count = value->as.sequence.storage ? value->as.sequence.storage->count
                                                    : value->as.sequence.count;
            break;
        case V_SCOPED:
            if(state_payload) { status=CAPTURE_REJECTED; goto done; }
            break;
        case V_STATE:
            if (state_payload) { status = CAPTURE_REJECTED; goto done; }
            break;
        case V_CLOSURE:
            if (state_payload) { status = CAPTURE_REJECTED; goto done; }
            /* fall through */
        case V_RECORD: case V_VARIANT:
            children = value->as.named.values;
            child_count = value->as.named.count;
            break;
        default:
            /* Fail closed for native capabilities, iterators, Void and future
             * kinds. A new kind needs an explicit capture/lifetime decision. */
            status = CAPTURE_REJECTED;
            goto done;
        }
        for (size_t i = 0; i < child_count; i++) {
            if (!children || !children[i]) { status = CAPTURE_REJECTED; goto done; }
            if (!capture_enqueue(&walk, children[i])) { status = CAPTURE_OUT_OF_MEMORY; goto done; }
        }
    }
    if (state_payload) {
        /* Seal only after the complete graph passed admission. Retaining a
         * Value does not increment its backing storage reference count. */
        for (size_t i = 0; i < walk.count; i++) {
            const Value *value = walk.queue[i];
            if ((value->kind == V_ARRAY || value->kind == V_MAP || value->kind == V_SET) &&
                value->as.sequence.storage) value->as.sequence.storage->sealed = true;
        }
    }
done:
    free(walk.slots);
    free(walk.queue);
    return status;
}

CaptureCheck value_capture_check(Value *const *values, size_t count)
{
    return value_graph_check(values, count, false);
}

CaptureCheck value_state_payload_check(Value *value)
{
    return value_graph_check(&value, 1, true);
}

Value *value_closure(const char *target, Value *const *captures, size_t count,
                     CaptureCheck *status)
{
    *status = target && *target ? value_capture_check(captures, count) : CAPTURE_REJECTED;
    if (*status != CAPTURE_ALLOWED) return NULL;
    if (count > SIZE_MAX / sizeof(Value *)) { *status = CAPTURE_OUT_OF_MEMORY; return NULL; }
    Value *value = value_new_extended(V_CLOSURE);
    if (!value) { *status = CAPTURE_OUT_OF_MEMORY; return NULL; }
    value->as.named.name = copy_text(target);
    value->as.named.values = count ? calloc(count, sizeof(Value *)) : NULL;
    value->as.named.count = count;
    if (!value->as.named.name || (count && !value->as.named.values)) {
        release(value);
        *status = CAPTURE_OUT_OF_MEMORY;
        return NULL;
    }
    for (size_t i = 0; i < count; i++) value->as.named.values[i] = retain(captures[i]);
    return value;
}
