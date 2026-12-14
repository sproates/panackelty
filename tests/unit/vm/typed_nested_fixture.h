#ifndef PANACKELTY_TYPED_NESTED_FIXTURE_H
#define PANACKELTY_TYPED_NESTED_FIXTURE_H
#include "typed_native.h"
#include "verify.h"
#include <assert.h>
#include <string.h>

enum { NEST_BYTES, NEST_STR, NEST_VOID, NEST_ARGUMENTS, NEST_TYPE_COUNT };
typedef struct {
    Program program;
    Function functions[2];
    Instruction main[2], code[4];
    char *parameters[2];
    uint32_t operands[2];
    VMSchemaBudget *budget;
} TypedNestedFixture;

static void typed_nested_fixture_destroy(TypedNestedFixture *f)
{
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}

static bool typed_nested_fixture_init(TypedNestedFixture *f, bool arguments)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_BYTES, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_VOID, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}
    };
    uint32_t child = NEST_STR, binders[] = {0, 0};
    VMSchemaInput input = {NULL, 0, types, NEST_TYPE_COUNT, &child, 1, NULL, 0, binders, 2};
    uint32_t parameters[] = {NEST_BYTES, NEST_ARGUMENTS};
    size_t count = arguments ? 2 : 1;
    VMSchemaFunction contracts[] = {{0, 0, 0, 0, NEST_VOID, SCHEMA_PURE},
        {1, 1, 0, (uint32_t)count, NEST_VOID, SCHEMA_IMPURE}};
    VMSchemaFunctions functions = {contracts, 2, parameters, count};
    f->budget = vm_schema_budget_create(SIZE_MAX);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget, &input, &functions, NULL, &status);
    if (!f->program.schema_owner) return false;
    f->main[0] = (Instruction){.op = OP_CONST, .constant = {.tag = 5}};
    f->main[1] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "main", .pure = true, .ins = f->main, .ins_count = 2};
    static char *names[] = {"bytecode", "arguments"};
    for (size_t i = 0; i < count; i++) {
        f->parameters[i] = names[i];
        f->operands[i] = parameters[i];
        f->code[i] = (Instruction){.op = OP_LOAD, .name = names[i]};
    }
    f->code[count] = (Instruction){.op = OP_TYPED_HOST_CALL,
        .name = arguments ? "run_bytecode_args" : "run_bytecode", .arity = (uint8_t)count,
        .count = count, .type_arguments = f->operands, .target = NEST_VOID};
    f->code[count + 1] = (Instruction){.op = OP_RETURN};
    f->functions[1] = (Function){.name = "operation", .params = f->parameters,
        .param_count = count, .ins = f->code, .ins_count = count + 2};
    f->program.functions = f->functions;
    f->program.count = 2;
    f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}

/* Independent small wire children, shared by native admission and fault tests. */
typedef struct { uint8_t data[8192]; size_t length; } NestedBytes;
static void nested_uint(NestedBytes *b, uint32_t value, unsigned width)
{
    assert(b->length + width <= sizeof(b->data));
    for (unsigned i = width; i; i--) b->data[b->length++] = (uint8_t)(value >> ((i - 1) * 8));
}
static void nested_text(NestedBytes *b, const char *text)
{
    size_t length = strlen(text);
    nested_uint(b, (uint32_t)length, 2);
    assert(b->length + length <= sizeof(b->data));
    memcpy(b->data + b->length, text, length); b->length += length;
}
static void nested_section(NestedBytes *b, const NestedBytes *section)
{
    nested_uint(b, (uint32_t)section->length, 4);
    assert(b->length + section->length <= sizeof(b->data));
    memcpy(b->data + b->length, section->data, section->length); b->length += section->length;
}
static void nested_type(NestedBytes *b, uint8_t kind, uint32_t target, uint32_t count)
{
    nested_uint(b, kind, 1); nested_uint(b, target, 4);
    nested_uint(b, VM_SCHEMA_CLOSED, 4); nested_uint(b, 0, 4); nested_uint(b, count, 4);
}
static void nested_function(NestedBytes *b, const char *name, unsigned effect, size_t instructions)
{
    nested_text(b, name); nested_uint(b, effect, 1); nested_uint(b, 0, 1);
    nested_uint(b, (uint32_t)instructions, 4);
}
static void nested_seven(NestedBytes *b)
{
    nested_uint(b, OP_CONST, 1); nested_uint(b, 0, 1); nested_uint(b, 1, 2); nested_uint(b, 7, 1);
}
/* 0: typed argv; 1: typed record; 2: typed callable; 3: unclosed SHA;
 * 4: async child service; 5: runtime trap; 6: unclosed gzip. */
static NestedBytes typed_nested_composite(unsigned mode)
{
    NestedBytes b = {{0}, 0}, schema = {{0}, 0}, functions = {{0}, 0}, variants = {{0}, 0};
    memcpy(b.data, "PANACKBC\0", 9); b.length = 9;
    assert(mode == 1 || mode == 2);
        nested_uint(&b, 10, 2); nested_uint(&b, mode == 2 ? 2 : 1, 2);
    {
        nested_uint(&schema, mode == 1 ? 1 : 0, 4); nested_uint(&schema, 2, 4);
        nested_uint(&schema, mode == 2 ? 1 : 0, 4); nested_uint(&schema, mode == 1 ? 1 : 0, 4); nested_uint(&schema, 2, 4);
        if (mode == 1) {
            nested_uint(&schema, SCHEMA_STANDALONE, 1);
            nested_text(&schema, ""); nested_text(&schema, ""); nested_text(&schema, "child.panack"); nested_text(&schema, "Box");
            nested_uint(&schema, 1, 4); nested_uint(&schema, 0, 4); nested_uint(&schema, 1, 4);
        }
        nested_type(&schema, SCHEMA_CORE, SCHEMA_NAT, 0);
        nested_type(&schema, mode == 1 ? SCHEMA_NOMINAL : SCHEMA_CALLABLE, mode == 1 ? 0 : SCHEMA_PURE, mode == 1 ? 0 : 1);
        if (mode == 1) { nested_text(&schema, "value"); nested_uint(&schema, 0, 4); }
        else nested_uint(&schema, 0, 4);
        nested_uint(&schema, 0, 4); nested_uint(&schema, 0, 4);
        unsigned count = mode == 1 ? 1 : 2;
        nested_uint(&functions, count, 4); nested_uint(&functions, 0, 4);
        for (unsigned i = 0; i < count; i++) {
            nested_uint(&functions, i, 4); nested_uint(&functions, i, 4);
            nested_uint(&functions, 0, 4); nested_uint(&functions, 0, 4);
            nested_uint(&functions, mode == 1 || i == 1 ? 1 : 0, 4); nested_uint(&functions, SCHEMA_PURE, 1);
        }
        for (unsigned i = 0; i < 3; i++) nested_uint(&variants, 0, 4);
        nested_section(&b, &schema); nested_section(&b, &functions); nested_section(&b, &variants);
    }
    if (mode == 2) {
        nested_function(&b, "child", 1, 2); nested_seven(&b); nested_uint(&b, OP_RETURN, 1);
    }
    nested_function(&b, "main", 1, mode == 1 ? 3 : 2);
    if (mode == 1) {
        nested_seven(&b); nested_uint(&b, OP_TYPED_RECORD, 1); nested_uint(&b, 1, 4); nested_uint(&b, 1, 2);
    } else if (mode == 2) {
        nested_uint(&b, OP_TYPED_FUNCTION, 1); nested_text(&b, "child"); nested_uint(&b, 1, 4);
    }
    nested_uint(&b, OP_RETURN, 1);
    return b;
}
#include "typed_nested_artifacts.h"
static NestedBytes typed_nested_child(unsigned mode)
{
    if (mode == 1 || mode == 2) return typed_nested_composite(mode);
    NestedBytes child = {{0}, 0};
    const uint8_t *bytes = NULL;
    switch (mode) {
    case 0: bytes = nested_child_0; child.length = sizeof(nested_child_0); break;
    case 3: bytes = nested_child_3; child.length = sizeof(nested_child_3); break;
    case 4: bytes = nested_child_4; child.length = sizeof(nested_child_4); break;
    case 5: bytes = nested_child_5; child.length = sizeof(nested_child_5); break;
    case 6: bytes = nested_child_6; child.length = sizeof(nested_child_6); break;
    case 7: bytes = nested_child_7; child.length = sizeof(nested_child_7); break;
    default: assert(false);
    }
    assert(child.length <= sizeof(child.data));
    memcpy(child.data, bytes, child.length);
    return child;
}
/* Locate the body name after the three length-prefixed typed sections. */
static void typed_nested_remove_main(NestedBytes *child)
{
    size_t offset = 13;
    for (unsigned section = 0; section < 3; section++) {
        assert(offset + 4 <= child->length);
        const uint8_t *p = child->data + offset;
        size_t length = ((size_t)p[0] << 24) | ((size_t)p[1] << 16) | ((size_t)p[2] << 8) | p[3];
        offset += 4 + length;
        assert(offset <= child->length);
    }
    /* The argument child contains its imported wrapper before main. Find the
       encoded main name and require exactly one occurrence. */
    size_t found = 0;
    for (; offset + 12 <= child->length; offset++) {
        if (child->data[offset] == 0 && child->data[offset + 1] == 4 &&
            !memcmp(child->data + offset + 2, "main", 4)) {
            memcpy(child->data + offset + 2, "fail", 4); found++;
        }
    }
    assert(found == 1);
}
#endif
