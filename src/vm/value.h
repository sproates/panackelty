#ifndef PANACKELTY_VALUE_H
#define PANACKELTY_VALUE_H

#include "bigint.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Reference-counted values. Constructors return one owned reference unless documented otherwise. */

typedef enum {
    V_PATH,
    V_DURATION,
    V_INSTANT,
    V_RAT,
    V_UNIT,
    V_NAT,
    V_INT,
    V_DEC,
    V_STR,
    V_BOOL,
    V_VOID,
    V_RANGE,
    V_ARRAY,
    V_RECORD,
    V_VARIANT,
    V_MAP,
    V_SET,
    V_BYTES,
    V_ITER,
    V_HTTP_STATE,
    V_HTTP_WRITER,
    V_HTTP_CONNECTION,
    V_DIRECTORY_STAGE,
    V_HTTP_STREAM,
    V_SHA256_CONTEXT,
    V_GZIP_DECODER,
    V_CLOSURE,
    V_STATE,
    V_WORKER_ENDPOINT,
    V_SCOPED
} ValueKind;

typedef struct Value Value;
typedef struct ArrayStorage ArrayStorage;
typedef struct CollectionIndex CollectionIndex;
typedef struct VMStageOwner VMStageOwner;
typedef struct VMHttpStreams VMHttpStreams;
typedef struct VMDigests VMDigests;
typedef struct VMGzipStreams VMGzipStreams;
typedef struct VMHttpState VMHttpState;
typedef struct VMHttpWriter VMHttpWriter;
typedef struct VMHttpConnection VMHttpConnection;

typedef struct {
    size_t count;
    Value **items;
    ArrayStorage *storage;
    CollectionIndex *index;
    size_t lookup_count;
    /* Every logical array item has the first item's checked nominal stamp/kind. */
    bool uniform_nominal;
} Sequence;

typedef struct {
    PnBigInt coefficient;
    int exponent;
    bool negative_zero;
} Decimal;

typedef struct {
    char *name;
    size_t count;
    char **names;
    Value **values;
    union {
        struct VMSchemaCall *schema_call; /* Typed closures retain their body environment. */
        size_t variant_index; /* Checked variants only, local to their enum. */
    };
} NamedValues;

typedef struct {
    Value *iterable;
    size_t index;
    PnBigInt cursor;
} Iterator;

struct Value {
    union {
        size_t refs; /* SIZE_MAX denotes an immutable immortal value. */
        Value *release_next; /* Worklist link only after the last reference dies. */
    };
    ValueKind kind;
    /* Keep the flags beside the tag to share its alignment padding. */
    bool worker_endpoint_contained; /* Legacy endpoints or scoped capabilities, recursively. */
    bool key_forbidden; /* Logical contents include State, a callable or a capability. */
    bool named_packed; /* Named payload shares the Value allocation. */
    bool extended; /* First member of an ExtendedValue when set. */

    union {
        PnBigInt integer;
        Decimal decimal;

        struct {
            PnBigInt numerator, denominator;
        } rational;

        struct {
            size_t length, characters;
            bool ascii;
            uint8_t *data;
        } bytes;

        bool boolean;

        struct {
            PnBigInt start, end;
        } range;

        Sequence sequence;
        NamedValues named;
        Iterator iterator;
        struct { Value *payload; const void *reservation; } state;

        /* Identity only: safe to release after the native owner is destroyed. */
        struct {
            uint64_t service, generation;
            size_t queue;
        } worker_endpoint;
        struct { uint64_t owner, generation; size_t slot; uint32_t family; } scoped;
        struct { VMStageOwner *owner; size_t slot; } directory_stage;
        struct { VMHttpStreams *owner; size_t slot; } http_stream;
        struct { VMDigests *owner; size_t slot; } sha256;
        struct { VMGzipStreams *owner; size_t slot; } gzip;
        VMHttpState *http_state;
        VMHttpWriter *http_writer;
        VMHttpConnection *http_connection;
    } as;
};

/* The base must be first. Only extended constructors reserve this suffix.
 * Borrow the original pointer rather than copying a base with extended set.
 * Packed field pointers and names follow the entire allocated header. */
typedef struct {
    Value base;
    struct VMSchemaHandle *schema_type;
    struct VMSnapshotReservation *snapshot;
} ExtendedValue;

static inline ExtendedValue *value_extended(Value *value)
{
    return value->extended ? (ExtendedValue *)value : NULL;
}

static inline struct VMSchemaHandle *value_schema(const Value *value)
{
    return value->extended ? ((const ExtendedValue *)value)->schema_type : NULL;
}

static inline struct VMSnapshotReservation *value_snapshot(const Value *value)
{
    return value->extended ? ((const ExtendedValue *)value)->snapshot : NULL;
}

/* NULL is accepted by both reference operations. */
Value *retain(Value *value);
void release(Value *value);

Value *value_new(ValueKind kind);
Value *value_new_extended(ValueKind kind);
/* Shared immutable Boolean; cannot fail. Balance ownership with retain/release as usual. */
Value *value_bool(bool value);
/* Distinct shared immutable Unit and Void values; cannot fail. */
Value *value_unit(void);
Value *value_void(void);
Value *value_big(ValueKind kind, const PnBigInt *number);
Value *value_size(size_t number);

/* Copies bytes. V_STR callers supply valid UTF-8; cached offsets assume that invariant. */
Value *value_data(ValueKind kind, const uint8_t *data, size_t length);
/* Copy borrowed byte spans into one owned result. NULL is allowed for empty spans. */
Value *value_data_join(ValueKind kind, const uint8_t *left, size_t left_length,
                      const uint8_t *right, size_t right_length);
/* Both inputs must be valid V_STR values with constructor-maintained metadata. */
Value *value_string_concat(const Value *left, const Value *right);
/* Position, SIZE_MAX (absent), or VALUE_COLLECTION_ERROR (comparison OOM). */
#define VALUE_COLLECTION_ERROR (SIZE_MAX - 1)
size_t value_collection_find(Value *collection, const Value *key);
/* Both inputs must be arrays; the result retains their elements independently. */
Value *value_array_concat(const Value *left, const Value *right);

/* Copies the container and retains each child; the input array stays caller-owned. */
Value *value_sequence(ValueKind kind, Value **items, size_t count);

/* Borrows both inputs and returns a new persistent array version. */
Value *value_array_append(Value *array, Value *item);

/* Copies names and retains fields/payloads. names is NULL for variants. */
Value *named_value(ValueKind kind, const char *name, char **names, Value **values, size_t count);
Value *extended_named_value(ValueKind kind, const char *name, char **names, Value **values, size_t count);

/* Closure environments own retained immutable values and shared State handles.
 * Iterators and native resources are not eligible captures. */
typedef enum { CAPTURE_ALLOWED, CAPTURE_REJECTED, CAPTURE_OUT_OF_MEMORY } CaptureCheck;
CaptureCheck value_capture_check(Value *const *values, size_t count);
/* Internal State admission: reject capabilities and seal owned array storage
 * against later hidden suffixes. Does not distinguish legacy string callables. */
CaptureCheck value_state_payload_check(Value *value);
/* Borrows target/captures. On failure, status distinguishes rejection from OOM. */
Value *value_closure(const char *target, Value *const *captures, size_t count,
                     CaptureCheck *status);

typedef enum { VALUE_UNEQUAL = 0, VALUE_EQUAL = 1, VALUE_EQUALITY_ERROR = 2 } ValueEquality;
/* ERROR means traversal allocation failed, never a false equality result. */
ValueEquality value_equal(const Value *left, const Value *right);
bool value_index(const Value *value, size_t *index);
char *copy_text(const char *text);

#endif
