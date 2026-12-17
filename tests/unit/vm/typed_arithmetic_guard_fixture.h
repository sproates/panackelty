#ifndef PANACKELTY_TYPED_ARITHMETIC_GUARD_FIXTURE_H
#define PANACKELTY_TYPED_ARITHMETIC_GUARD_FIXTURE_H
#include "schema.h"
#include <string.h>

typedef struct {
    VMSchemaBudget *budget;
    VMSchemaOwner *owner;
    VMSchemaHandle *nat, *integer, *natural_guard, *integer_guard, *state, *box;
} TypedArithmeticGuardFixture;
static void typed_arithmetic_guard_fixture_destroy(TypedArithmeticGuardFixture *f)
{
    vm_schema_handle_release(f->nat); vm_schema_handle_release(f->integer);
    vm_schema_handle_release(f->natural_guard); vm_schema_handle_release(f->integer_guard);
    vm_schema_handle_release(f->state); vm_schema_handle_release(f->box);
    vm_schema_owner_release(f->owner); vm_schema_budget_release(f->budget);
}
static bool typed_arithmetic_guard_fixture_base(TypedArithmeticGuardFixture *f,
    const VMSchemaGuardNode *nodes, size_t count, uint32_t base)
{
    memset(f, 0, sizeof(*f));
    if (!count || count > VM_SCHEMA_MAX_GUARD_RULE) return false;
    VMSchemaType types[] = {{SCHEMA_CORE, base == SCHEMA_DEC ? SCHEMA_DEC : SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, base, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0}, {SCHEMA_GUARD, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 0, 1}, {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0}};
    uint32_t args[] = {3}, binders[] = {0, 0, 0};
    VMSchemaRecord records[] = {{SCHEMA_STANDALONE, "", "", "arithmetic", "Natural", 0, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "arithmetic", "Integer", 1, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "arithmetic", "Box", 2, 0, 1, false}};
    VMSchemaField field = {"value", 3};
    VMSchemaInput input = {records, 3, types, 6, args, 1, &field, 1, binders, 3};
    VMSchemaGuard guards[] = {{0, 0, 0, (uint32_t)count}, {1, 1, (uint32_t)count, (uint32_t)count}};
    VMSchemaGuardNode copied[VM_SCHEMA_MAX_GUARD_RULE * 2];
    memcpy(copied, nodes, count * sizeof(*nodes)); memcpy(copied + count, nodes, count * sizeof(*nodes));
    VMSchemaGuards predicates = {guards, 2, copied, count * 2};
    f->budget = vm_schema_budget_create(SIZE_MAX); if (!f->budget) return false;
    VMSchemaStatus status;
    f->owner = vm_schema_owner_create_guarded(f->budget, &input, NULL, NULL, &predicates, &status);
    if (!f->owner) return false;
    VMSchemaHandle **handles[] = {&f->nat, &f->integer, &f->natural_guard, &f->integer_guard, &f->state, &f->box};
    for (size_t i = 0; i < 6; i++)
        if (vm_schema_resolve(f->owner, (uint32_t)i, VM_SCHEMA_CLOSED, NULL, 0, handles[i]) != SCHEMA_OK) return false;
    return true;
}
static bool typed_arithmetic_guard_fixture_nodes(TypedArithmeticGuardFixture *f,
    const VMSchemaGuardNode *nodes, size_t count)
{
    return typed_arithmetic_guard_fixture_base(f, nodes, count, SCHEMA_INT);
}
static bool typed_decimal_guard_fixture_init(TypedArithmeticGuardFixture *f)
{
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_DEC_LITERAL, 0, 0, "0.25"},
        {GUARD_ADD, 0, 1, ""}, {GUARD_DEC_LITERAL, 0, 0, "2.0"}, {GUARD_MUL, 2, 3, ""},
        {GUARD_DEC_LITERAL, 0, 0, "2.500"}, {GUARD_TERM_EQ, 4, 5, ""}};
    return typed_arithmetic_guard_fixture_base(f, nodes, 7, SCHEMA_DEC);
}
static bool typed_arithmetic_guard_fixture_init(TypedArithmeticGuardFixture *f)
{
    /* Exact division identity, followed by a Euclidean divisibility condition. */
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_DIV, 0, 0, "3"},
        {GUARD_NAT_LITERAL, 0, 0, "3"}, {GUARD_MUL, 1, 2, ""}, {GUARD_TERM_EQ, 3, 0, ""},
        {GUARD_MOD, 0, 0, "3"}, {GUARD_NAT_LITERAL, 0, 0, "0"}, {GUARD_TERM_LE, 5, 6, ""},
        {GUARD_AND, 4, 7, ""}};
    return typed_arithmetic_guard_fixture_nodes(f, nodes, 9);
}
#endif
