#ifndef PANACKELTY_TYPED_DOMAIN_GUARD_FIXTURE_H
#define PANACKELTY_TYPED_DOMAIN_GUARD_FIXTURE_H
#include "schema.h"
#include <string.h>

enum { DG_NAT, DG_INT, DG_DEC, DG_RAT, DG_STR, DG_PARAMETER,
    DG_LABEL, DG_SHORT, DG_ORDERED_NAT, DG_ORDERED_INT, DG_ORDERED_DEC, DG_ORDERED_RAT,
    DG_HIDDEN, DG_MAP, DG_SET, DG_NESTED, DG_EXACT,
    DG_ARRAY_NAT, DG_ARRAY_INT, DG_PAIR_NAT, DG_PAIR_INT, DG_PAIR_DEC, DG_PAIR_RAT,
    DG_STATE_NAT, DG_ARRAY_STATE, DG_MAP_BASE, DG_SET_BASE, DG_OPTION_RESOURCE,
    DG_ARRAY_OPTION, DG_STATE_RAT, DG_ARRAY_RECORD, DG_ARRAY_LABEL, DG_HOLDER, DG_MAYBE, DG_SPANS, DG_COUNT };
typedef struct {
    VMSchemaBudget *budget;
    VMSchemaOwner *owner;
    VMSchemaHandle *types[DG_COUNT];
} TypedDomainGuardFixture;

static void typed_domain_guard_fixture_destroy(TypedDomainGuardFixture *f)
{
    for (size_t i = 0; i < DG_COUNT; i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->owner); vm_schema_budget_release(f->budget);
}

static bool typed_domain_guard_fixture_init(TypedDomainGuardFixture *f)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_DEC, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_RAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, 6, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 2, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 3, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 4, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 5, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 7, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 8, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 9, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 11, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 12, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
        {SCHEMA_NOMINAL, 6, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 6, VM_SCHEMA_CLOSED, 1, 1},
        {SCHEMA_NOMINAL, 6, VM_SCHEMA_CLOSED, 2, 1},
        {SCHEMA_NOMINAL, 6, VM_SCHEMA_CLOSED, 3, 1},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 4, 1},
        {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 5, 2},
        {SCHEMA_COLLECTION, SCHEMA_SET, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 10, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 7, 1},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 8, 1},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 9, 1},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 10, 1},
        {SCHEMA_NOMINAL, 13, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 14, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 15, VM_SCHEMA_CLOSED, 0, 0}};
    uint32_t args[] = {DG_NAT, DG_INT, DG_DEC, DG_RAT, DG_STATE_NAT, DG_STR, DG_NAT,
        DG_OPTION_RESOURCE, DG_ORDERED_RAT, DG_ORDERED_NAT, DG_LABEL};
    uint32_t binders[] = {0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const char *names[] = {"Label", "Short", "OrderedNat", "OrderedInt", "OrderedDec", "OrderedRat",
        "Pair", "Hidden", "OneMap", "OneSet", "OptionResource", "Nested", "ExactlyThree", "Holder", "Maybe", "Spans"};
    VMSchemaRecord records[16];
    for (size_t i = 0; i < 16; i++) records[i] =
        (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "domains", names[i], (uint32_t)i, i == 13 ? 2u : 0u, i == 6 || i == 13 ? 2u : 0u, false};
    VMSchemaField fields[] = {{"left", DG_PARAMETER}, {"right", DG_PARAMETER},
        {"ordered", DG_ORDERED_RAT}, {"spans", DG_SPANS}};
    VMSchemaInput input = {records, 16, types, DG_COUNT, args, 11, fields, 4, binders, 16};
    VMSchemaEnum groups[] = {{10, 0, 2}, {14, 2, 2}};
    VMSchemaVariant variants[] = {{"None", 0, 0}, {"Some", 0, 1}, {"None", 1, 0}, {"Some", 1, 1}};
    uint32_t payloads[] = {DG_STATE_NAT, DG_ORDERED_RAT};
    VMSchemaVariants choices = {groups, 2, variants, 4, payloads, 2};
    VMSchemaGuard guards[] = {{0, DG_STR, 0, 7}, {1, DG_ARRAY_NAT, 7, 3},
        {2, DG_PAIR_NAT, 10, 1}, {3, DG_PAIR_INT, 11, 1}, {4, DG_PAIR_DEC, 12, 1},
        {5, DG_PAIR_RAT, 13, 1}, {7, DG_ARRAY_STATE, 14, 1}, {8, DG_MAP_BASE, 15, 3},
        {9, DG_SET_BASE, 18, 3}, {11, DG_ARRAY_OPTION, 21, 1}, {12, DG_ARRAY_INT, 22, 3},
        {15, DG_ARRAY_RECORD, 25, 1}};
    VMSchemaGuardNode nodes[] = {
        {GUARD_LEN_GE, 0, 0, "1"}, {GUARD_LEN_LE, 0, 0, "3"}, {GUARD_AND, 0, 1, ""},
        {GUARD_NON_BLANK, 0, 0, ""}, {GUARD_AND, 2, 3, ""}, {GUARD_CONTROL_FREE, 0, 0, ""}, {GUARD_AND, 4, 5, ""},
        {GUARD_LEN_GE, 0, 0, "1"}, {GUARD_LEN_LE, 0, 0, "2"}, {GUARD_AND, 0, 1, ""},
        {GUARD_FIELD_LE, 0, 1, ""}, {GUARD_FIELD_LE, 0, 1, ""},
        {GUARD_FIELD_LT, 0, 1, ""}, {GUARD_FIELD_LT, 0, 1, ""}, {GUARD_LEN_LE, 0, 0, "0"},
        {GUARD_LEN_GE, 0, 0, "1"}, {GUARD_LEN_LE, 0, 0, "1"}, {GUARD_AND, 0, 1, ""},
        {GUARD_LEN_GE, 0, 0, "1"}, {GUARD_LEN_LE, 0, 0, "1"}, {GUARD_AND, 0, 1, ""},
        {GUARD_LEN_LE, 0, 0, "0"},
        {GUARD_LEN_GE, 0, 0, "3"}, {GUARD_LEN_LE, 0, 0, "3"}, {GUARD_AND, 0, 1, ""},
        {GUARD_LEN_LE, 0, 0, "2"}};
    VMSchemaGuards predicates = {guards, 12, nodes, 26};
    f->budget = vm_schema_budget_create(SIZE_MAX); if (!f->budget) return false;
    VMSchemaStatus status;
    f->owner = vm_schema_owner_create_guarded(f->budget, &input, NULL, &choices, &predicates, &status);
    if (!f->owner) return false;
    for (size_t i = 0; i < DG_COUNT; i++) if (i != DG_PARAMETER &&
        vm_schema_resolve(f->owner, (uint32_t)i, VM_SCHEMA_CLOSED, NULL, 0, &f->types[i]) != SCHEMA_OK) return false;
    return true;
}
#endif
