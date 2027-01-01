#include "disassemble.h"
#include "schema.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static void text(FILE *out, const char *value, size_t length)
{
    fputc('"', out);
    for (size_t i = 0; i < length; i++) {
        unsigned char c = (unsigned char)value[i];
        if (c == '"' || c == '\\') fprintf(out, "\\%c", c);
        else if (c < 32 || c == 127) fprintf(out, "\\x%02x", c);
        else fputc(c, out);
    }
    fputc('"', out);
}
static void name(FILE *out, const char *value) { text(out, value, strlen(value)); }
static void strings(FILE *out, char *const *items, size_t count)
{
    fputc('[', out);
    for (size_t i = 0; i < count; i++) { if (i) fputc(',', out); name(out, items[i]); }
    fputc(']', out);
}
static void types(FILE *out, const uint32_t *items, size_t count)
{
    fputc('[', out);
    for (size_t i = 0; i < count; i++) { if (i) fputc(',', out); fprintf(out, "t%" PRIu32, items[i]); }
    fputc(']', out);
}
static bool constant(FILE *out, const Constant *value)
{
    if (value->tag <= 2) {
        char *number = pn_big_string(&value->number);
        if (!number) return false;
        fprintf(out, "%s:%s%s", value->tag == 0 ? "Nat" : value->tag == 1 ? "Int" : "DecParts",
                value->tag == 2 && value->boolean && pn_big_is_zero(&value->number) ? "-" : "", number);
        if (value->tag == 2) fprintf(out, "e%+d", value->exponent);
        free(number);
    } else if (value->tag == 3) { fputs("Str:", out); text(out, value->text, value->text_length); }
    else if (value->tag == 4) fputs(value->boolean ? "Bool:true" : "Bool:false", out);
    else if (value->tag == 5) fputs("Void", out);
    else return false;
    return !ferror(out);
}
static bool instruction(FILE *out, const Instruction *in)
{
    static const char *const names[] = {
        "CONST", "LOAD", "STORE", "POP", "UNARY", "BINARY", "MAKE_RANGE", "MAKE_ARRAY",
        "INDEX_GET", "INTERPOLATE", "ITER_INIT", "ITER_NEXT", "MAKE_RECORD", "FIELD_GET",
        "MAKE_VARIANT", "MATCH_VARIANT", "MATCH_FAIL", "CALL", "JUMP_FALSE", "JUMP", "RETURN",
        "CALL_VALUE", "AWAIT_CALL", "AWAIT_VALUE", "TYPED_RECORD", "TYPED_CALL", "TYPED_CONVERT",
        "TYPED_VARIANT", "TYPED_MATCH", "TYPED_AWAIT_CALL", "TYPED_NATIVE_AWAIT", "TYPED_FUNCTION",
        "TYPED_CLOSURE", "TYPED_STATE_CREATE", "TYPED_TCP_AWAIT", "TYPED_HTTP_CALL", "TYPED_HOST_CALL", "SCOPED_CALL"
    };
    if (in->op >= sizeof(names) / sizeof(names[0])) return false;
    fputs(names[in->op], out);
    switch (in->op) {
    case OP_CONST: fputc('|', out); return constant(out, &in->constant);
    case OP_LOAD: case OP_STORE: case OP_ITER_INIT: case OP_FIELD_GET:
        fputc('|', out); name(out, in->name); break;
    case OP_UNARY: {
        static const char *const operators[] = {"-", "!"};
        if (in->code >= sizeof(operators) / sizeof(operators[0])) return false;
        fprintf(out, "|operator=%s", operators[in->code]); break;
    }
    case OP_BINARY: {
        static const char *const operators[] = {"+", "-", "*", "/", "%", "==", "!=", "<", "<=", ">", ">=", "&&", "||"};
        if (in->code >= sizeof(operators) / sizeof(operators[0])) return false;
        fprintf(out, "|operator=%s", operators[in->code]); break;
    }
    case OP_MAKE_ARRAY: fprintf(out, "|count=%zu", in->count); break;
    case OP_INTERPOLATE: fputc('|', out); strings(out, in->items, in->count); break;
    case OP_ITER_NEXT:
        fputc('|', out); name(out, in->name); fputc('|', out); name(out, in->name2);
        fprintf(out, "|target=%" PRIu32, in->target); break;
    case OP_MAKE_RECORD: fputc('|', out); name(out, in->name); fputc('|', out); strings(out, in->items, in->count); break;
    case OP_MAKE_VARIANT:
        fputc('|', out); name(out, in->name); fputc('|', out); name(out, in->name2);
        fprintf(out, "|count=%zu", in->count); break;
    case OP_MATCH_VARIANT:
        fputc('|', out); name(out, in->name); fprintf(out, "|target=%" PRIu32, in->target); break;
    case OP_CALL: case OP_AWAIT_CALL:
        fputc('|', out); name(out, in->name); fprintf(out, "|arity=%u", in->arity); break;
    case OP_CALL_VALUE: case OP_AWAIT_VALUE: fprintf(out, "|arity=%u", in->arity); break;
    case OP_JUMP: case OP_JUMP_FALSE: fprintf(out, "|target=%" PRIu32, in->target); break;
    case OP_TYPED_RECORD: fprintf(out, "|type=t%" PRIu32 "|count=%zu", in->target, in->count); break;
    case OP_TYPED_CONVERT: fprintf(out, "|from=t%" PRIu32 "|to=t%zu", in->target, in->count); break;
    case OP_TYPED_VARIANT: fprintf(out, "|type=t%" PRIu32 "|variant=%u|count=%zu", in->target, in->arity, in->count); break;
    case OP_TYPED_MATCH: fprintf(out, "|type=t%zu|variant=%u|target=%" PRIu32, in->count, in->arity, in->target); break;
    case OP_TYPED_FUNCTION: case OP_TYPED_STATE_CREATE:
        fputc('|', out); name(out, in->name); fprintf(out, "|type=t%" PRIu32, in->target); break;
    case OP_TYPED_CALL: case OP_TYPED_AWAIT_CALL: case OP_TYPED_CLOSURE:
        fputc('|', out); name(out, in->name); fprintf(out, "|arity=%u|types=", in->arity);
        types(out, in->type_arguments, in->count);
        if (in->op == OP_TYPED_CLOSURE) fprintf(out, "|type=t%" PRIu32, in->target);
        break;
    case OP_TYPED_NATIVE_AWAIT:
        fputc('|', out); name(out, in->name); fprintf(out, "|arity=%u|result=t%" PRIu32, in->arity, in->target); break;
    case OP_TYPED_TCP_AWAIT: case OP_TYPED_HTTP_CALL: case OP_SCOPED_CALL:
    case OP_TYPED_HOST_CALL:
        fputc('|', out); name(out, in->name); fprintf(out, "|arity=%u|types=", in->arity);
        types(out, in->type_arguments, in->count); fprintf(out, "|result=t%" PRIu32, in->target); break;
    case OP_POP: case OP_MAKE_RANGE: case OP_INDEX_GET: case OP_MATCH_FAIL: case OP_RETURN: break;
    default: return false;
    }
    return !ferror(out);
}
static bool schemas(FILE *out, const VMSchemaOwner *owner)
{
    for (size_t i = 0;; i++) {
        const VMSchemaRecord *r = vm_schema_record(owner, i);
        if (!r) break;
        fprintf(out, "DECLARATION|%zu|package=%u|", i, (unsigned)r->package);
        name(out, r->package_name); fputc('|', out); name(out, r->package_version);
        fputc('|', out); name(out, r->module); fputc('|', out); name(out, r->name);
        fprintf(out, "|binder=%" PRIu32 "|fields=%" PRIu32 ":%" PRIu32, r->binder, r->field_start, r->field_count);
        if (r->opaque) fputs("|opaque", out);
        fputc('\n', out);
    }
    for (size_t i = 0;; i++) {
        const VMSchemaType *t = vm_schema_type(owner, i);
        if (!t) break;
        fprintf(out, "TYPE|t%zu|kind=%u|target=%" PRIu32 "|binder=%" PRIu32 "|arguments=", i, (unsigned)t->kind, t->target, t->binder);
        fputc('[', out);
        for (size_t j = 0; j < t->argument_count; j++) {
            uint32_t argument = 0;
            if (j) fputc(',', out);
            if (!vm_schema_argument(owner, t->argument_start + j, &argument)) return false;
            fprintf(out, "t%" PRIu32, argument);
        }
        fputs("]\n", out);
    }
    for (size_t i = 0;; i++) {
        const VMSchemaField *field = vm_schema_field(owner, i);
        if (!field) break;
        fprintf(out, "FIELD|%zu|", i); name(out, field->name);
        fprintf(out, "|type=t%" PRIu32 "\n", field->type);
    }
    for (size_t i = 0;; i++) {
        uint32_t arity = 0;
        if (!vm_schema_binder(owner, i, &arity)) break;
        fprintf(out, "BINDER|%zu|arity=%" PRIu32 "\n", i, arity);
    }
    for (size_t i = 0;; i++) {
        const VMSchemaFunction *function = vm_schema_function(owner, i);
        if (!function) break;
        fprintf(out, "CONTRACT|%" PRIu32 "|binder=%" PRIu32 "|parameters=[", function->function, function->binder);
        for (size_t j = 0; j < function->parameter_count; j++) {
            uint32_t type = 0;
            if (!vm_schema_parameter(owner, function->parameter_start + j, &type)) return false;
            if (j) fputc(',', out);
            fprintf(out, "t%" PRIu32, type);
        }
        fprintf(out, "]|result=t%" PRIu32 "|effect=%u\n", function->result, (unsigned)function->effect);
    }
    for (uint32_t i = 0; vm_schema_record(owner, i); i++) {
        const VMSchemaEnum *enumeration = vm_schema_enum(owner, i);
        if (enumeration) {
            fprintf(out, "ENUM|%" PRIu32 "|variants=%" PRIu32 ":%" PRIu32 "\n", i, enumeration->variant_start, enumeration->variant_count);
            for (size_t j = 0; j < enumeration->variant_count; j++) {
                const VMSchemaVariant *variant = vm_schema_variant(owner, enumeration->variant_start + j);
                if (!variant) return false;
                fprintf(out, "VARIANT|%" PRIu32 "|%zu|", i, j); name(out, variant->name);
                fputs("|payload=[", out);
                for (size_t k = 0; k < variant->payload_count; k++) {
                    uint32_t type = 0;
                    if (!vm_schema_payload(owner, variant->payload_start + k, &type)) return false;
                    if (k) fputc(',', out);
                    fprintf(out, "t%" PRIu32, type);
                }
                fputs("]\n", out);
            }
        }
        const VMSchemaGuard *guard = vm_schema_guard(owner, i);
        if (guard) fprintf(out, "GUARD|%" PRIu32 "|base=t%" PRIu32 "|nodes=%" PRIu32 ":%" PRIu32 "|predicate-not-expanded\n",
                           i, guard->base, guard->node_start, guard->node_count);
    }
    return !ferror(out);
}
bool disassemble_program(FILE *out, const Program *program)
{
    if (!out || !program || !program->verified_function_order ||
        !program_typed_version(program->typed_version) || !program->verified_typed) return false;
    fputs("BYTECODE|10\n", out);
    if (program->schema_owner && !schemas(out, program->schema_owner)) return false;
    for (size_t i = 0; i < program->count; i++) {
        const Function *function = &program->functions[i];
        fputs("FUNCTION|", out); name(out, function->name);
        fprintf(out, "|%s|", function->is_async ? "async" : function->pure ? "pure" : "impure");
        strings(out, function->params, function->param_count); fputc('\n', out);
        for (size_t pc = 0; pc < function->ins_count; pc++) {
            fprintf(out, "%zu|", pc);
            if (!instruction(out, &function->ins[pc])) return false;
            fputc('\n', out);
        }
    }
    return !ferror(out);
}
