#include "decode.h"

#include "program.h"
#include "utf8.h"

#include <stdlib.h>
#include <string.h>

/* Bounded v9 and opt-in v10 decoding. No runtime values or host operations are created here. */

#define MAX_FUNCTIONS 4096u
#define MAX_INSTRUCTIONS 4000000u
#define MAX_NAME 1024u
#define MAX_TEXT (1024u * 1024u)
#define MAX_DIGITS 4096u

typedef struct {
    const uint8_t *data;
    size_t len, at;
    const char *error;
    bool typed_names;
} Reader;

static void fail(Reader *r, const char *message)
{
    if (!r->error) {
        r->error = message;
    }
}

static bool take(Reader *r, size_t n, const uint8_t **out)
{
    if (n > r->len - r->at) {
        fail(r, "truncated data");
        return false;
    }
    *out = r->data + r->at;
    r->at += n;
    return true;
}

static bool u8(Reader *r, uint8_t *out)
{
    const uint8_t *p;
    if (!take(r, 1, &p)) {
        return false;
    }
    *out = p[0];
    return true;
}

static bool u16(Reader *r, uint16_t *out)
{
    const uint8_t *p;
    if (!take(r, 2, &p)) {
        return false;
    }
    *out = (uint16_t)((p[0] << 8) | p[1]);
    return true;
}

static bool u32(Reader *r, uint32_t *out)
{
    const uint8_t *p;
    if (!take(r, 4, &p)) {
        return false;
    }
    *out = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
    return true;
}

static char *schema_text(Reader *r, char *arena, size_t capacity, size_t *used,
                         VMSchemaStatus *status)
{
    uint16_t length;
    const uint8_t *bytes;
    if (!u16(r, &length)) return NULL;
    if (length > VM_SCHEMA_MAX_NAME || (size_t)length + 1 > VM_SCHEMA_MAX_TEXT - *used) {
        *status = SCHEMA_LIMIT;
        fail(r, "schema text exceeds limit");
        return NULL;
    }
    if (!take(r, length, &bytes)) return NULL;
    /* A shortened input buffer is malformed, not exhaustion of the configured
     * text quota. Check wire availability before the transient arena bound. */
    if ((size_t)length + 1 > capacity - *used) {
        fail(r, "invalid schema text storage");
        return NULL;
    }
    if (memchr(bytes, 0, length) || !utf8(bytes, length)) {
        fail(r, "invalid schema text");
        return NULL;
    }
    char *name = arena + *used;
    memcpy(name, bytes, length);
    name[length] = 0;
    *used += (size_t)length + 1;
    return name;
}

/* Predicate literals have their own bounded scratch arena. Declaration names
 * retain their independent aggregate text quota. The schema section still has
 * its existing byte ceiling, including this optional extension. */
static char *guard_literal(Reader *r, char *arena, size_t capacity, size_t *used,
                           VMSchemaStatus *status)
{
    uint16_t length; const uint8_t *bytes;
    if (!u16(r, &length)) return NULL;
    if (length > VM_SCHEMA_MAX_GUARD_DIGITS + 1) {
        *status = SCHEMA_LIMIT; fail(r, "guard literal exceeds limit"); return NULL;
    }
    if (!take(r, length, &bytes)) return NULL;
    if ((size_t)length + 1 > capacity - *used || memchr(bytes, 0, length)) {
        fail(r, "invalid guard literal"); return NULL;
    }
    char *literal = arena + *used;
    memcpy(literal, bytes, length); literal[length] = 0; *used += (size_t)length + 1;
    return literal;
}

static VMSchemaStatus decode_schema_tables(const uint8_t *data, size_t length,
    const VMSchemaFunctions *functions, const VMSchemaVariants *variants,
    VMSchemaBudget *budget, VMSchemaOwner **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (length > MAX_SCHEMA_SECTION) return SCHEMA_LIMIT;
    if (!data || !budget) return SCHEMA_INVALID;
    Reader r = {data, length, 0, NULL, false};
    uint32_t records, types, arguments, fields, binders;
    if (!u32(&r, &records) || !u32(&r, &types) || !u32(&r, &arguments) ||
        !u32(&r, &fields) || !u32(&r, &binders)) return SCHEMA_INVALID;
    if (records > VM_SCHEMA_MAX_DECLARATIONS || types > VM_SCHEMA_MAX_TYPES ||
        arguments > VM_SCHEMA_MAX_ARGUMENTS || fields > VM_SCHEMA_MAX_FIELDS ||
        binders > VM_SCHEMA_MAX_BINDERS) return SCHEMA_LIMIT;
    /* Counts are capped before multiplication/allocation. Even empty names need
     * their length prefix; reject impossible counts before allocating scratch. */
    size_t minimum = (size_t)records * 21 + (size_t)types * 17 +
                     (size_t)arguments * 4 + (size_t)fields * 6 + (size_t)binders * 4;
    if (minimum > r.len - r.at) return SCHEMA_INVALID;
    VMSchemaGuard *guard = NULL; VMSchemaGuardNode *node = NULL;
    char *literal_arena = NULL; size_t literal_capacity = 0, literal_used = 0;
    uint32_t guard_count = 0, node_count = 0;
    VMSchemaRecord *record = records ? calloc(records, sizeof(*record)) : NULL;
    VMSchemaType *type = types ? calloc(types, sizeof(*type)) : NULL;
    uint32_t *argument = arguments ? calloc(arguments, sizeof(*argument)) : NULL;
    VMSchemaField *field = fields ? calloc(fields, sizeof(*field)) : NULL;
    uint32_t *binder = binders ? calloc(binders, sizeof(*binder)) : NULL;
    /* Wire text has a two-byte length prefix, whereas copied text needs only a
     * one-byte terminator. The section length therefore bounds arena storage. */
    size_t capacity = length < VM_SCHEMA_MAX_TEXT ? length : VM_SCHEMA_MAX_TEXT;
    char *arena = records || fields ? malloc(capacity) : NULL;
    VMSchemaStatus status = SCHEMA_INVALID;
    if ((records && !record) || (types && !type) || (arguments && !argument) ||
        (fields && !field) || (binders && !binder) || ((records || fields) && !arena)) {
        status = SCHEMA_NO_MEMORY;
        goto cleanup;
    }
    size_t used = 0;
    for (size_t i = 0; i < records && !r.error; i++) {
        uint8_t package;
        if (!u8(&r, &package)) break;
        if (package > SCHEMA_TOOLCHAIN) { fail(&r, "unknown schema package"); break; }
        record[i].package = (VMSchemaPackage)package;
        record[i].package_name = schema_text(&r, arena, capacity, &used, &status);
        if (r.error) break;
        record[i].package_version = schema_text(&r, arena, capacity, &used, &status);
        if (r.error) break;
        record[i].module = schema_text(&r, arena, capacity, &used, &status);
        if (r.error) break;
        record[i].name = schema_text(&r, arena, capacity, &used, &status);
        if (r.error || !u32(&r, &record[i].binder) || !u32(&r, &record[i].field_start) ||
            !u32(&r, &record[i].field_count)) break;
    }
    for (size_t i = 0; i < types && !r.error; i++) {
        uint8_t kind;
        if (!u8(&r, &kind)) break;
        if (kind > SCHEMA_SCOPED) { fail(&r, "unknown schema type"); break; }
        type[i].kind = (VMSchemaTypeKind)kind;
        if (!u32(&r, &type[i].target) || !u32(&r, &type[i].binder) ||
            !u32(&r, &type[i].argument_start) || !u32(&r, &type[i].argument_count)) break;
    }
    for (size_t i = 0; i < arguments && !r.error; i++) u32(&r, &argument[i]);
    for (size_t i = 0; i < fields && !r.error; i++) {
        field[i].name = schema_text(&r, arena, capacity, &used, &status);
        if (r.error || !u32(&r, &field[i].type)) break;
    }
    for (size_t i = 0; i < binders && !r.error; i++) u32(&r, &binder[i]);
    if (!r.error && r.len - r.at >= 4 && !memcmp(r.data + r.at, "GRD1", 4)) {
        const uint8_t *magic = NULL;
        if (!take(&r, 4, &magic) || memcmp(magic, "GRD1", 4) ||
            !u32(&r, &guard_count) || !u32(&r, &node_count)) goto cleanup;
        if (guard_count > VM_SCHEMA_MAX_DECLARATIONS || node_count > VM_SCHEMA_MAX_GUARD_NODES) {
            status = SCHEMA_LIMIT; goto cleanup;
        }
        if ((size_t)guard_count * 16 + (size_t)node_count * 11 > r.len - r.at) goto cleanup;
        guard = guard_count ? calloc(guard_count, sizeof(*guard)) : NULL;
        node = node_count ? calloc(node_count, sizeof(*node)) : NULL;
        literal_capacity = (size_t)node_count * (VM_SCHEMA_MAX_GUARD_DIGITS + 2);
        if (literal_capacity > r.len - r.at) literal_capacity = r.len - r.at;
        literal_arena = node_count ? malloc(literal_capacity) : NULL;
        if ((node_count && !literal_arena) || (guard_count && !guard) || (node_count && !node)) { status = SCHEMA_NO_MEMORY; goto cleanup; }
        for (size_t i = 0; i < guard_count && !r.error; i++) {
            u32(&r, &guard[i].declaration); u32(&r, &guard[i].base);
            u32(&r, &guard[i].node_start); u32(&r, &guard[i].node_count);
        }
        for (size_t i = 0; i < node_count && !r.error; i++) {
            uint8_t op;
            if (!u8(&r, &op) || !u32(&r, &node[i].left) || !u32(&r, &node[i].right)) break;
            node[i].op = (VMSchemaGuardOp)op;
            node[i].literal = guard_literal(&r, literal_arena, literal_capacity, &literal_used, &status);
        }
    }
    if (!r.error && r.at != r.len) {
        const uint8_t *magic = NULL;
        uint32_t count = 0, previous = 0;
        if (!take(&r, 4, &magic) || memcmp(magic, "OPQ1", 4) || !u32(&r, &count)) goto cleanup;
        if (count > VM_SCHEMA_MAX_DECLARATIONS) { status = SCHEMA_LIMIT; goto cleanup; }
        if (!count || count > records || (size_t)count * 4 > r.len - r.at) goto cleanup;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t target;
            if (!u32(&r, &target) || target >= records || (i && target <= previous)) goto cleanup;
            record[target].opaque = true;
            previous = target;
        }
    }
    if (r.error || r.at != r.len) goto cleanup;
    VMSchemaInput input = {record, records, type, types, argument, arguments,
                            field, fields, binder, binders};
    VMSchemaGuards guards = {guard, guard_count, node, node_count};
    *out = vm_schema_owner_create_guarded(budget, &input, functions, variants, &guards, &status);
cleanup:
    free(guard); free(node); free(literal_arena);
    free(record);
    free(type);
    free(argument);
    free(field);
    free(binder);
    free(arena);
    return status;
}

VMSchemaStatus decode_schema(const uint8_t *data, size_t length, VMSchemaBudget *budget,
                             VMSchemaOwner **out)
{
    return decode_schema_tables(data, length, NULL, NULL, budget, out);
}

static VMSchemaStatus decode_schema_function_tables(const uint8_t *data, size_t length,
    const uint8_t *functions, size_t function_length, const VMSchemaVariants *variants,
    VMSchemaBudget *budget, VMSchemaOwner **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (length > MAX_SCHEMA_SECTION || function_length > MAX_SCHEMA_FUNCTION_SECTION)
        return SCHEMA_LIMIT;
    if (!data || !functions || !budget) return SCHEMA_INVALID;
    Reader r = {functions, function_length, 0, NULL, false};
    uint32_t count, parameters;
    if (!u32(&r, &count) || !u32(&r, &parameters)) return SCHEMA_INVALID;
    if (count > VM_SCHEMA_MAX_FUNCTIONS || parameters > VM_SCHEMA_MAX_PARAMETERS)
        return SCHEMA_LIMIT;
    /* Count bounds make both products safe on supported 32/64-bit hosts. The
     * section has fixed-width entries, so check the exact size before allocation. */
    size_t size = (size_t)count * 21 + (size_t)parameters * 4;
    if (size != r.len - r.at) return SCHEMA_INVALID;
    VMSchemaFunction *contracts = count ? calloc(count, sizeof(*contracts)) : NULL;
    uint32_t *types = parameters ? calloc(parameters, sizeof(*types)) : NULL;
    VMSchemaStatus status = SCHEMA_INVALID;
    if ((count && !contracts) || (parameters && !types)) {
        status = SCHEMA_NO_MEMORY;
        goto cleanup;
    }
    for (size_t i = 0; i < count && !r.error; i++) {
        VMSchemaFunction *f = &contracts[i];
        uint8_t effect;
        if (!u32(&r, &f->function) || !u32(&r, &f->binder) ||
            !u32(&r, &f->parameter_start) || !u32(&r, &f->parameter_count) ||
            !u32(&r, &f->result) || !u8(&r, &effect)) break;
        if (effect > SCHEMA_ASYNC) { fail(&r, "unknown schema function effect"); break; }
        f->effect = (VMSchemaEffect)effect;
    }
    for (size_t i = 0; i < parameters && !r.error; i++) u32(&r, &types[i]);
    if (r.error) goto cleanup;
    VMSchemaFunctions input = {contracts, count, types, parameters};
    status = decode_schema_tables(data, length, &input, variants, budget, out);
cleanup:
    free(contracts);
    free(types);
    return status;
}

VMSchemaStatus decode_schema_with_functions(const uint8_t *data, size_t length,
    const uint8_t *functions, size_t function_length, VMSchemaBudget *budget,
    VMSchemaOwner **out)
{
    return decode_schema_function_tables(data, length, functions, function_length, NULL, budget, out);
}

VMSchemaStatus decode_schema_full(const uint8_t *data, size_t length,
    const uint8_t *functions, size_t function_length, const uint8_t *variants,
    size_t variant_length, VMSchemaBudget *budget, VMSchemaOwner **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (length > MAX_SCHEMA_SECTION || function_length > MAX_SCHEMA_FUNCTION_SECTION ||
        variant_length > MAX_SCHEMA_VARIANT_SECTION) return SCHEMA_LIMIT;
    if (!data || !functions || !variants || !budget) return SCHEMA_INVALID;
    Reader r = {variants, variant_length, 0, NULL, false};
    uint32_t enums, choices, payloads;
    if (!u32(&r, &enums) || !u32(&r, &choices) || !u32(&r, &payloads)) return SCHEMA_INVALID;
    if (enums > VM_SCHEMA_MAX_DECLARATIONS || choices > VM_SCHEMA_MAX_VARIANTS ||
        payloads > VM_SCHEMA_MAX_PAYLOADS) return SCHEMA_LIMIT;
    size_t minimum = (size_t)enums * 12 + (size_t)choices * 10 + (size_t)payloads * 4;
    if (minimum > r.len - r.at) return SCHEMA_INVALID;
    VMSchemaEnum *groups = enums ? calloc(enums, sizeof(*groups)) : NULL;
    VMSchemaVariant *choice = choices ? calloc(choices, sizeof(*choice)) : NULL;
    uint32_t *types = payloads ? calloc(payloads, sizeof(*types)) : NULL;
    size_t capacity = variant_length < VM_SCHEMA_MAX_TEXT ? variant_length : VM_SCHEMA_MAX_TEXT;
    char *arena = choices ? malloc(capacity) : NULL;
    VMSchemaStatus status = SCHEMA_INVALID;
    if ((enums && !groups) || (choices && (!choice || !arena)) || (payloads && !types)) {
        status = SCHEMA_NO_MEMORY;
        goto cleanup;
    }
    for (size_t i = 0; i < enums && !r.error; i++) {
        if (!u32(&r, &groups[i].declaration) || !u32(&r, &groups[i].variant_start) ||
            !u32(&r, &groups[i].variant_count)) break;
    }
    size_t used = 0;
    for (size_t i = 0; i < choices && !r.error; i++) {
        choice[i].name = schema_text(&r, arena, capacity, &used, &status);
        if (r.error || !u32(&r, &choice[i].payload_start) || !u32(&r, &choice[i].payload_count)) break;
    }
    for (size_t i = 0; i < payloads && !r.error; i++) u32(&r, &types[i]);
    if (r.error || r.at != r.len) goto cleanup;
    VMSchemaVariants input = {groups, enums, choice, choices, types, payloads};
    status = decode_schema_function_tables(data, length, functions, function_length, &input, budget, out);
cleanup:
    free(groups); free(choice); free(types); free(arena);
    return status;
}

static char *text(Reader *r, bool name)
{
    uint32_t n32 = 0;
    uint16_t n16 = 0;
    size_t n;
    if (name) {
        if (!u16(r, &n16)) {
            return NULL;
        }
        n = n16;
        if (n > MAX_NAME) {
            fail(r, "name exceeds limit");
            return NULL;
        }
    } else {
        if (!u32(r, &n32)) {
            return NULL;
        }
        n = n32;
        if (n > MAX_TEXT) {
            fail(r, "text exceeds limit");
            return NULL;
        }
    }
    const uint8_t *p;
    if (!take(r, n, &p)) {
        return NULL;
    }
    if (r->typed_names && name && (!n || memchr(p, 0, n))) {
        fail(r, "invalid executable name");
        return NULL;
    }
    if (!utf8(p, n)) {
        fail(r, "invalid UTF-8");
        return NULL;
    }
    char *v = malloc(n + 1);
    if (!v) {
        fail(r, "out of memory");
        return NULL;
    }
    memcpy(v, p, n);
    v[n] = 0;
    return v;
}

static bool read_nat(Reader *r, PnBigInt *out)
{
    uint16_t n;
    const uint8_t *p;
    pn_big_init(out);
    if (!u16(r, &n)) {
        return false;
    }
    size_t max_bytes = (MAX_DIGITS * 3322u + 7999u) / 8000u;
    if (n > max_bytes) {
        fail(r, "integer exceeds digit limit");
        return false;
    }
    if (!take(r, n, &p)) {
        return false;
    }
    if (n && p[0] == 0) {
        fail(r, "non-minimal integer");
        return false;
    }
    if (!pn_big_from_bytes(out, p, n)) {
        fail(r, "out of memory");
        return false;
    }
    char *digits = pn_big_string(out);
    if (!digits) {
        fail(r, "out of memory");
        return false;
    }
    if (strlen(digits) > MAX_DIGITS) {
        fail(r, "integer exceeds digit limit");
    }
    free(digits);
    return !r->error;
}

static bool read_decimal(Reader *r, Constant *out)
{
    uint8_t sign;
    uint16_t ex, digits;
    const uint8_t *p;
    if (!u8(r, &sign) || !u16(r, &ex) || !u16(r, &digits)) {
        return false;
    }
    out->boolean = sign != 0;
    out->exponent = (int16_t)ex;
    if (sign > 1 || !digits || out->exponent > 4096 || out->exponent < -4096 ||
        digits > MAX_DIGITS) {
        fail(r, "invalid decimal");
        return false;
    }
    size_t bytes = (digits + 1) / 2;
    if (!take(r, bytes, &p)) {
        return false;
    }
    char *value = malloc(digits);
    if (!value) {
        fail(r, "out of memory");
        return false;
    }
    for (size_t i = 0; i < digits; i++) {
        uint8_t d = (i & 1) ? p[i / 2] & 15 : p[i / 2] >> 4;
        if (d > 9) {
            free(value);
            fail(r, "invalid decimal digit");
            return false;
        }
        value[i] = (char)('0' + d);
    }
    if ((digits & 1) && (p[bytes - 1] & 15) != 15) {
        free(value);
        fail(r, "invalid decimal padding");
        return false;
    }
    if (digits > 1 && value[0] == '0') {
        free(value);
        fail(r, "non-minimal decimal coefficient");
        return false;
    }
    bool ok = pn_big_from_digits(&out->number, value, digits, sign ? -1 : 1);
    free(value);
    if (!ok) {
        fail(r, "out of memory");
    }
    return ok;
}

static bool read_constant(Reader *r, Constant *out)
{
    uint8_t sign;
    memset(out, 0, sizeof(*out));
    pn_big_init(&out->number);
    if (!u8(r, &out->tag)) {
        return false;
    }
    switch (out->tag) {
    case 0:
        return read_nat(r, &out->number);
    case 1:
        if (!u8(r, &sign) || sign > 1) {
            fail(r, "invalid integer sign");
            return false;
        }
        if (!read_nat(r, &out->number)) {
            return false;
        }
        if (sign && pn_big_is_zero(&out->number)) {
            fail(r, "negative zero integer");
            return false;
        }
        if (sign) {
            out->number.sign = -1;
        }
        return true;
    case 2:
        return read_decimal(r, out);
    case 3: {
        size_t start = r->at;
        out->text = text(r, false);
        if (out->text) {
            out->text_length = r->at - start - 4;
        }
        return out->text != NULL;
    }
    case 4:
        if (!u8(r, &sign) || sign > 1) {
            fail(r, "invalid Bool constant");
            return false;
        }
        out->boolean = sign != 0;
        return true;
    case 5:
        return true;
    default:
        fail(r, "unknown constant tag");
        return false;
    }
}

static char **strings(Reader *r, uint16_t count, bool names)
{
    char **items = calloc(count, sizeof(char *));
    if (count && !items) {
        fail(r, "out of memory");
        return NULL;
    }
    for (uint16_t i = 0; i < count && !r->error; i++) {
        size_t start = r->at;
        items[i] = text(r, names);
        /* Typed INTERPOLATE parts use C strings, unlike length-bearing constants. */
        if (r->typed_names && !names && items[i] && strlen(items[i]) != r->at - start - 4) {
            fail(r, "NUL in typed interpolation part");
        }
    }
    if (r->error) {
        for (uint16_t i = 0; i < count; i++) {
            free(items[i]);
        }
        free(items);
        return NULL;
    }
    return items;
}

static bool instruction(Reader *r, Instruction *in)
{
    uint16_t count;
    uint32_t ignored;
    memset(in, 0, sizeof(*in));
    if (!u8(r, &in->op)) {
        return false;
    }
    switch (in->op) {
    case OP_TYPED_MATCH:
        if (!u32(r, &ignored) || !u8(r, &in->arity) || !u32(r, &in->target)) return false;
        in->count = ignored;
        return true;
    case OP_TYPED_VARIANT:
        if (!u32(r, &in->target) || !u8(r, &in->arity) || !u16(r, &count)) return false;
        if (count > VM_SCHEMA_MAX_ARITY) { fail(r, "typed constructor arity exceeds limit"); return false; }
        in->count = count;
        return true;
    case OP_TYPED_CONVERT:
        if (!u32(r, &in->target) || !u32(r, &ignored)) return false;
        in->count = ignored;
        return true;
    case OP_TYPED_STATE_CREATE:
        in->arity = 1;
        /* Creation has one ordinary value operand and an explicit State type. */
        /* fall through */
    case OP_TYPED_FUNCTION:
        in->name = text(r, true);
        return in->name && u32(r, &in->target);
    case OP_SCOPED_CALL:
    case OP_TYPED_HOST_CALL:
    case OP_TYPED_HTTP_CALL:
    case OP_TYPED_TCP_AWAIT:
        in->name = text(r, true);
        if (!in->name || !u8(r, &in->arity)) return false;
        if (in->arity > VM_SCHEMA_MAX_ARITY) { fail(r, "typed call arity exceeds limit"); return false; }
        in->count = in->arity;
        if (in->count) {
            in->type_arguments = calloc(in->count, sizeof(uint32_t));
            if (!in->type_arguments) { fail(r, "native VM out of memory"); return false; }
        }
        for (size_t i = 0; i < in->count; i++)
            if (!u32(r, &in->type_arguments[i])) return false;
        return u32(r, &in->target);
    case OP_TYPED_NATIVE_AWAIT:
        in->name = text(r, true);
        if (!in->name || !u8(r, &in->arity) || !u32(r, &in->target)) return false;
        if (in->arity > VM_SCHEMA_MAX_ARITY) { fail(r, "typed call arity exceeds limit"); return false; }
        return true;
    case OP_TYPED_CLOSURE:
    case OP_TYPED_AWAIT_CALL:
    case OP_TYPED_CALL: {
        uint8_t generics;
        in->name = text(r, true);
        if (!in->name || !u8(r, &in->arity) || !u8(r, &generics)) return false;
        if (generics > VM_SCHEMA_MAX_ARITY || in->arity > VM_SCHEMA_MAX_ARITY) {
            fail(r, "typed call arity exceeds limit"); return false;
        }
        in->count = generics;
        if (generics) {
            in->type_arguments = calloc(generics, sizeof(uint32_t));
            if (!in->type_arguments) { fail(r, "native VM out of memory"); return false; }
        }
        for (size_t i = 0; i < generics; i++)
            if (!u32(r, &in->type_arguments[i])) return false;
        return in->op != OP_TYPED_CLOSURE || u32(r, &in->target);
    }
    case OP_TYPED_RECORD:
        if (!u32(r, &in->target) || !u16(r, &count)) return false;
        if (count > VM_SCHEMA_MAX_ARITY) { fail(r, "typed constructor arity exceeds limit"); return false; }
        in->count = count;
        return true;
    case OP_CONST:
        return read_constant(r, &in->constant);
    case OP_LOAD:
    case OP_STORE:
    case OP_ITER_INIT:
    case OP_FIELD_GET:
        in->name = text(r, true);
        return !r->error;
    case OP_POP:
    case OP_MAKE_RANGE:
    case OP_INDEX_GET:
    case OP_MATCH_FAIL:
    case OP_RETURN:
        return true;
    case OP_AWAIT_VALUE:
    case OP_CALL_VALUE:
        if (!u8(r, &in->arity)) return false;
        if (in->arity > VM_SCHEMA_MAX_ARITY) { fail(r, "typed call arity exceeds limit"); return false; }
        return true;
    case OP_UNARY:
        if (!u8(r, &in->code) || in->code > 1) {
            fail(r, "unknown unary operator");
            return false;
        }
        return true;
    case OP_BINARY:
        if (!u8(r, &in->code) || in->code > 12) {
            fail(r, "unknown binary operator");
            return false;
        }
        return true;
    case OP_MAKE_ARRAY:
        if (!u16(r, &count)) {
            return false;
        }
        in->count = count;
        return true;
    case OP_INTERPOLATE:
        if (!u16(r, &count)) {
            return false;
        }
        in->count = count;
        in->items = strings(r, count, false);
        return !r->error;
    case OP_ITER_NEXT:
        in->name = text(r, true);
        in->name2 = text(r, true);
        return in->name && in->name2 && u32(r, &in->target);
    case OP_MAKE_RECORD:
        in->name = text(r, true);
        if (!in->name || !u16(r, &count)) {
            return false;
        }
        in->count = count;
        in->items = strings(r, count, true);
        return !r->error;
    case OP_MAKE_VARIANT:
        in->name = text(r, true);
        in->name2 = text(r, true);
        if (!in->name || !in->name2 || !u16(r, &count)) {
            return false;
        }
        in->count = count;
        return true;
    case OP_MATCH_VARIANT:
        in->name = text(r, true);
        return in->name && u32(r, &in->target);
    case OP_AWAIT_CALL:
    case OP_CALL:
        in->name = text(r, true);
        return in->name && u8(r, &in->arity);
    case OP_JUMP_FALSE:
    case OP_JUMP:
        return u32(r, &in->target);
    default:
        (void)ignored;
        fail(r, "unknown bytecode opcode");
        return false;
    }
}

bool decode(const uint8_t *data, size_t length, Program *p, const char **error)
{
    memset(p, 0, sizeof(*p));
    Reader r = {data, length, 0, NULL, false};
    const uint8_t *magic;
    uint16_t version, count;
    if (length > MAX_ARTIFACT) {
        *error = "artifact exceeds size limit";
        return false;
    }
    if (!take(&r, 9, &magic) || memcmp(magic, "PANACKBC\0", 9)) {
        *error = "not a Panackelty bytecode file";
        return false;
    }
    if (!u16(&r, &version)) {
        *error = r.error;
        return false;
    }
    if (!program_typed_version(version)) {
        *error = "unsupported bytecode version";
        return false;
    }
    r.typed_names = true;
    if (!u16(&r, &count)) {
        *error = r.error;
        return false;
    }
    if (count > MAX_FUNCTIONS) {
        *error = "function count exceeds limit";
        return false;
    }
    p->count = count;
    p->functions = calloc(count, sizeof(Function));
    if (count && !p->functions) {
        *error = "out of memory";
        return false;
    }
    size_t total = 0;
    {
        const uint8_t *sections[3] = {0};
        uint32_t lengths[3] = {0};
        const size_t limits[] = {MAX_SCHEMA_SECTION, MAX_SCHEMA_FUNCTION_SECTION, MAX_SCHEMA_VARIANT_SECTION};
        for (size_t i = 0; i < 3 && !r.error; i++) {
            if (!u32(&r, &lengths[i])) break;
            if (lengths[i] > limits[i]) { fail(&r, "typed section exceeds limit"); break; }
            take(&r, lengths[i], &sections[i]);
        }
        VMSchemaBudget *budget = NULL;
        if (!r.error) {
            budget = vm_schema_budget_create(MAX_TYPED_RETAINED);
            if (!budget) fail(&r, "out of memory");
        }
        if (!r.error) {
            VMSchemaStatus status = decode_schema_full(sections[0], lengths[0], sections[1], lengths[1],
                sections[2], lengths[2], budget, &p->schema_owner);
            if (status != SCHEMA_OK) fail(&r, status == SCHEMA_NO_MEMORY ? "out of memory" : "invalid typed schemas");
        }
        vm_schema_budget_release(budget);
        p->typed_version = version;
        if (version == 10 && p->schema_owner) {
            for (size_t i = 0; vm_schema_type(p->schema_owner, i); i++)
                if (vm_schema_type(p->schema_owner, i)->kind == SCHEMA_SCOPED)
                    fail(&r, "scoped capabilities require bytecode v11");
        }

    }
    for (size_t i = 0; i < count && !r.error; i++) {
        Function *f = &p->functions[i];
        uint8_t flags, params;
        uint32_t ins;
        f->name = text(&r, true);
        if (!f->name || !u8(&r, &flags) || flags > 2 || !u8(&r, &params)) {
            if (!r.error) {
                fail(&r, "invalid function flags");
            }
            break;
        }
        f->pure = flags == 1;
        f->is_async = flags == 2;
        f->param_count = params;
        f->params = calloc(params, sizeof(char *));
        if (params && !f->params) {
            fail(&r, "out of memory");
            break;
        }
        for (size_t j = 0; j < params && !r.error; j++) {
            f->params[j] = text(&r, true);
        }
        if (!u32(&r, &ins)) {
            break;
        }
        if (ins > 1000000u || total + ins > MAX_INSTRUCTIONS) {
            fail(&r, "instruction count exceeds limit");
            break;
        }
        total += ins;
        f->ins_count = ins;
        f->ins = calloc(ins, sizeof(Instruction));
        if (ins && !f->ins) {
            fail(&r, "out of memory");
            break;
        }
        for (size_t j = 0; j < ins && !r.error; j++) {
            instruction(&r, &f->ins[j]);
        }
    }
    if (!r.error && r.at != r.len) {
        fail(&r, "trailing data");
    }
    if (r.error) {
        *error = r.error;
        free_program(p);
        return false;
    }
    return true;
}
