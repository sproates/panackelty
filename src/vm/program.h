#ifndef PANACKELTY_PROGRAM_H
#define PANACKELTY_PROGRAM_H

#include "bigint.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* v10 remains readable for the accepted compiler seed during v11 integration. */
static inline bool program_typed_version(uint16_t version) { return version == 10 || version == 11; }

/* Decoded bytecode owns its names, constants, and instruction arrays. */

typedef struct {
    uint8_t tag;
    PnBigInt number;
    int16_t exponent;
    char *text;
    size_t text_length;
    bool boolean;
} Constant;

typedef struct {
    uint8_t op, code, arity;
    uint32_t target;
    char *name, *name2;
    size_t count;
    /* CALL target caches a verified native-result schema for builtins. Typed
     * user CALL/AWAIT_CALL/TYPED_CALL/TYPED_AWAIT_CALL cache a function index.
     * Neither cache is serialized; user indices require resolved_calls. */
    /* TYPED_NATIVE_AWAIT uses target for its result schema expression. */
    /* TYPED_CONVERT uses target/count for source/target schema expressions. */
    /* TYPED_VARIANT: target schema, arity variant, count payloads.
     * TYPED_MATCH: count schema, arity variant, target mismatch branch. */
    union {
        char **items;
        uint32_t *type_arguments; /* Typed calls/closures/TCP operands; count bounded by 64. */
    };
    Constant constant;
    /* Derived by verification, never serialized. The opcode selects the member. */
    union {
        size_t constant_slot;
        struct {
            const struct Builtin *resolved_builtin;
            struct Function *resolved_function;
        };
        struct {
            size_t local_slot, local_slot2;
        };
    };
} Instruction;

typedef struct Function {
    char *name;
    bool pure, is_async;
    bool local_effect; /* Derived by verification; never trusted from bytecode. */
    size_t param_count, ins_count;
    char **params;
    Instruction *ins;
    size_t local_count; /* Derived execution slots; parameters occupy the prefix. */
} Function;

typedef struct {
    size_t count;
    Function *functions;
    /* Independently retained metadata; current v9 decoding leaves this NULL.
     * The v10 decoder transfers one owner reference to the Program. */
    struct VMSchemaOwner *schema_owner;
    uint16_t typed_version;
    bool verified_typed;
    /* Verification proves immutable function names are in canonical order. */
    bool verified_function_order;
    bool resolved_calls; /* Published only after successful verification. */
    bool resolved_locals;
    bool resolved_constants;
    size_t constant_count;
} Program;

/* Wire values are fixed by bytecode/FORMAT.md. */
typedef enum {
    OP_CONST = 0,
    OP_LOAD = 1,
    OP_STORE = 2,
    OP_POP = 3,
    OP_UNARY = 4,
    OP_BINARY = 5,
    OP_MAKE_RANGE = 6,
    OP_MAKE_ARRAY = 7,
    OP_INDEX_GET = 8,
    OP_INTERPOLATE = 9,
    OP_ITER_INIT = 10,
    OP_ITER_NEXT = 11,
    OP_MAKE_RECORD = 12,
    OP_FIELD_GET = 13,
    OP_MAKE_VARIANT = 14,
    OP_MATCH_VARIANT = 15,
    OP_MATCH_FAIL = 16,
    OP_CALL = 17,
    OP_JUMP_FALSE = 18,
    OP_JUMP = 19,
    OP_RETURN = 20,
    OP_CALL_VALUE = 21,
    OP_AWAIT_CALL = 22,
    OP_AWAIT_VALUE = 23,
    OP_TYPED_RECORD = 24,
    OP_TYPED_CALL = 25,
    OP_TYPED_CONVERT = 26,
    OP_TYPED_VARIANT = 27,
    OP_TYPED_MATCH = 28,
    OP_TYPED_AWAIT_CALL = 29,
    OP_TYPED_NATIVE_AWAIT = 30,
    OP_TYPED_FUNCTION = 31,
    OP_TYPED_CLOSURE = 32,
    OP_TYPED_STATE_CREATE = 33,
    OP_TYPED_TCP_AWAIT = 34,
    OP_TYPED_HTTP_CALL = 35,
    OP_TYPED_HOST_CALL = 36,
    OP_SCOPED_CALL = 37,
} Opcode;

Function *program_function(Program *p, const char *name);
/* Releases a decoded or partially decoded program, then resets it to empty. */
void free_program(Program *p);

#endif
