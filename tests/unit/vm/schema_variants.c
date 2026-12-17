#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "schema.h"
#include "value.h"
#include "schema_variant_bytes.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    VMSchemaRecord declarations[4];
    VMSchemaEnum enums[4];
    VMSchemaVariant variants[7];
    VMSchemaType types[10];
    uint32_t arguments[6], binders[4], payloads[5];
    VMSchemaInput input;
    VMSchemaVariants table;
    char some[8];
} Variants;

static void fixture(Variants *f)
{
    memset(f, 0, sizeof(*f));
    const char *names[] = {"Option", "Result", "Tree", "Never"};
    for (uint32_t i = 0; i < 4; i++)
        f->declarations[i] = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "main", names[i], i, 0, 0, false};
    f->binders[0] = 1; f->binders[1] = 2; f->binders[2] = 1;
    f->enums[0] = (VMSchemaEnum){0, 0, 2};
    f->enums[1] = (VMSchemaEnum){1, 2, 2};
    f->enums[2] = (VMSchemaEnum){2, 4, 3};
    f->enums[3] = (VMSchemaEnum){3, 7, 0};
    strcpy(f->some, "Some");
    f->variants[0] = (VMSchemaVariant){"None", 0, 0};
    f->variants[1] = (VMSchemaVariant){f->some, 0, 1};
    f->variants[2] = (VMSchemaVariant){"Ok", 1, 1};
    f->variants[3] = (VMSchemaVariant){"Error", 2, 1};
    f->variants[4] = (VMSchemaVariant){"Empty", 3, 0};
    f->variants[5] = (VMSchemaVariant){"Leaf", 3, 1};
    f->variants[6] = (VMSchemaVariant){"Branch", 4, 1};
    f->types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
    f->types[1] = (VMSchemaType){SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0};
    f->types[2] = (VMSchemaType){SCHEMA_PARAMETER, 0, 0, 0, 0};
    f->types[3] = (VMSchemaType){SCHEMA_PARAMETER, 0, 1, 0, 0};
    f->types[4] = (VMSchemaType){SCHEMA_PARAMETER, 1, 1, 0, 0};
    f->types[5] = (VMSchemaType){SCHEMA_PARAMETER, 0, 2, 0, 0};
    f->types[6] = (VMSchemaType){SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 1};
    f->types[7] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1};
    f->types[8] = (VMSchemaType){SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 2, 2};
    f->types[9] = (VMSchemaType){SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 4, 1};
    f->arguments[0] = 5; f->arguments[1] = 6; f->arguments[2] = 0;
    f->arguments[3] = 1; f->arguments[4] = 0;
    f->payloads[0] = 2; f->payloads[1] = 3; f->payloads[2] = 4;
    f->payloads[3] = 5; f->payloads[4] = 7;
    f->input = (VMSchemaInput){f->declarations, 4, f->types, 10, f->arguments, 5, NULL, 0, f->binders, 4};
    f->table = (VMSchemaVariants){f->enums, 4, f->variants, 7, f->payloads, 5};
}

static void reject(VMSchemaBudget *budget, Variants *f, VMSchemaStatus expected)
{
    size_t before = vm_schema_budget_used(budget);
    VMSchemaStatus status;
    assert(!vm_schema_owner_create_full(budget, &f->input, NULL, &f->table, &status));
    assert(status == expected && vm_schema_budget_used(budget) == before);
}

static void native_variants(void)
{
    Variants f;
    fixture(&f);
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &f.input, NULL, &f.table, &status);
    assert(owner && status == SCHEMA_OK);
    size_t charge = vm_schema_owner_charge(owner);
    memset(f.some, 0, sizeof(f.some));
    assert(!strcmp(vm_schema_variant(owner, 1)->name, "Some"));
    assert(vm_schema_enum(owner, 2)->variant_start == 4 && vm_schema_enum(owner, 3)->variant_count == 0);
    assert(!vm_schema_enum(owner, 4) && !vm_schema_enum(NULL, 0) && !vm_schema_variant(owner, 7));
    uint32_t expression;
    assert(vm_schema_payload(owner, 4, &expression) && expression == 7);
    assert(!vm_schema_payload(owner, 5, &expression) && !vm_schema_payload(owner, 0, NULL));
    VMSchemaHandle *result = NULL, *tree = NULL, *ok = NULL, *error = NULL, *branch = NULL;
    assert(vm_schema_resolve(owner, 8, VM_SCHEMA_CLOSED, NULL, 0, &result) == SCHEMA_OK);
    assert(vm_schema_variant_payload(result, 0, 0, &ok) == SCHEMA_OK);
    assert(vm_schema_variant_payload(result, 1, 0, &error) == SCHEMA_OK);
    assert(vm_schema_handle_target(ok) == SCHEMA_STR && vm_schema_handle_target(error) == SCHEMA_INT);
    Value *text = value_data(V_STR, (const uint8_t *)"x", 1); assert(text);
    bool matches = false;
    assert(vm_schema_variant_payloads_check(result, 0, &text, 1, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_variant_payloads_check(result, 0, NULL, 0, &matches) == SCHEMA_INVALID && !matches);
    release(text);
    assert(vm_schema_resolve(owner, 9, VM_SCHEMA_CLOSED, NULL, 0, &tree) == SCHEMA_OK);
    assert(vm_schema_variant_payload(tree, 2, 0, &branch) == SCHEMA_OK);
    assert(vm_schema_handle_kind(branch) == SCHEMA_COLLECTION && vm_schema_handle_target(branch) == SCHEMA_ARRAY);
    bool equal;
    assert(vm_schema_handle_equal(tree, vm_schema_handle_argument(branch, 0), &equal) == SCHEMA_OK && equal);
    VMSchemaHandle *out = tree;
    assert(vm_schema_variant_payload(tree, 0, 0, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_payload(tree, 3, 0, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_payload(tree, 1, 1, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_payload(ok, 0, 0, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_payload(NULL, 0, 0, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_payload(tree, 1, 0, NULL) == SCHEMA_INVALID);
    out = tree;
    assert(vm_schema_record_field(tree, 0, &out) == SCHEMA_INVALID && !out);

    fixture(&f); f.table.enums = NULL; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.table.variants = NULL; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.table.payloads = NULL; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.table.enum_count = VM_SCHEMA_MAX_DECLARATIONS + 1u; reject(budget, &f, SCHEMA_LIMIT);
    fixture(&f); f.table.variant_count = VM_SCHEMA_MAX_VARIANTS + 1u; reject(budget, &f, SCHEMA_LIMIT);
    fixture(&f); f.table.payload_count = VM_SCHEMA_MAX_PAYLOADS + 1u; reject(budget, &f, SCHEMA_LIMIT);
    fixture(&f); f.enums[3].declaration = 4; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.declarations[0].opaque = true; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.enums[3].declaration = 2; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.enums[0].variant_start = 1; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.enums[2].variant_count = 2; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.table.enum_count = 2; reject(budget, &f, SCHEMA_INVALID); /* Unclaimed trailing variants. */
    fixture(&f); f.variants[6].payload_start = UINT32_MAX; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.variants[6].payload_count = 2; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.payloads[4] = 10; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.payloads[1] = 2; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.arguments[0] = 2; reject(budget, &f, SCHEMA_INVALID); /* Nested foreign Tree payload. */
    fixture(&f); f.variants[1].name = "None"; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.variants[1].name = ""; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f); f.variants[1].name = "\xff"; reject(budget, &f, SCHEMA_INVALID);
    fixture(&f);
    VMSchemaField field = {"record", 0};
    f.input.fields = &field; f.input.field_count = 1; f.declarations[0].field_count = 1;
    reject(budget, &f, SCHEMA_INVALID);
    f.declarations[0].field_count = 0; f.declarations[0].field_start = 1;
    reject(budget, &f, SCHEMA_INVALID);

    vm_schema_owner_release(owner); vm_schema_handle_release(result);
    vm_schema_handle_release(ok); vm_schema_handle_release(error); vm_schema_handle_release(tree);
    vm_schema_budget_close(budget); vm_schema_budget_release(budget);
    assert(!strcmp(vm_schema_variant(vm_schema_handle_owner(branch), 6)->name, "Branch"));
    vm_schema_handle_release(branch);
    fixture(&f);
    budget = vm_schema_budget_create(charge - 1); assert(budget); reject(budget, &f, SCHEMA_LIMIT);
    vm_schema_budget_release(budget);
    budget = vm_schema_budget_create(charge); assert(budget);
    owner = vm_schema_owner_create_full(budget, &f.input, NULL, &f.table, &status);
    assert(owner && vm_schema_budget_used(budget) == charge);
    vm_schema_budget_close(budget); reject(budget, &f, SCHEMA_CLOSED);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void variant_limits(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "m", "E", 0, 0, 0, false};
    uint32_t binder = 0, payloads[65] = {0};
    VMSchemaType type = {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
    VMSchemaInput input = {&record, 1, &type, 1, NULL, 0, NULL, 0, &binder, 1};
    VMSchemaEnum group = {0, 0, 64};
    VMSchemaVariant variants[65];
    char (*names)[1025] = calloc(65, sizeof(*names)); assert(names);
    for (size_t i = 0; i < 65; i++) {
        snprintf(names[i], sizeof(*names), "V%zu", i);
        variants[i] = (VMSchemaVariant){names[i], 0, 0};
    }
    variants[0].payload_count = 64;
    VMSchemaVariants table = {&group, 1, variants, 64, payloads, 65};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, NULL, &table, &status);
    assert(owner && status == SCHEMA_OK); vm_schema_owner_release(owner);
    group.variant_count = table.variant_count = 65;
    assert(!vm_schema_owner_create_full(budget, &input, NULL, &table, &status) && status == SCHEMA_LIMIT);
    group.variant_count = table.variant_count = 64;
    variants[0].payload_count = 65;
    assert(!vm_schema_owner_create_full(budget, &input, NULL, &table, &status) && status == SCHEMA_LIMIT);
    variants[0].payload_count = 64;
    /* Declaration names charge six bytes including terminators. 63 maximum
     * names plus one 954-byte name bring the combined text to exactly 65536. */
    for (size_t i = 0; i < 64; i++) {
        memset(names[i], 'x', 1024); names[i][0] = (char)('A' + i / 26);
        names[i][1] = (char)('a' + i % 26); names[i][1024] = 0;
    }
    names[63][954] = 0;
    owner = vm_schema_owner_create_full(budget, &input, NULL, &table, &status);
    assert(owner && status == SCHEMA_OK); vm_schema_owner_release(owner);
    names[63][954] = 'x'; names[63][955] = 0;
    assert(!vm_schema_owner_create_full(budget, &input, NULL, &table, &status) && status == SCHEMA_LIMIT);
    assert(!vm_schema_budget_used(budget));
    free(names); vm_schema_budget_release(budget);
}

static void wire_reject(VMSchemaBudget *budget, const uint8_t *bytes, size_t length, VMSchemaStatus expected)
{
    size_t before = vm_schema_budget_used(budget);
    VMSchemaOwner *owner = (VMSchemaOwner *)budget;
    assert(decode_schema_full(variant_schema_bytes, sizeof(variant_schema_bytes),
        variant_function_bytes, sizeof(variant_function_bytes), bytes, length, budget, &owner) == expected);
    assert(!owner && vm_schema_budget_used(budget) == before);
}

static void variant_wire(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    uint8_t bytes[sizeof(variant_bytes) + 1];
    memcpy(bytes, variant_bytes, sizeof(variant_bytes));
    VMSchemaOwner *owner = NULL;
    assert(decode_schema_full(variant_schema_bytes, sizeof(variant_schema_bytes),
        variant_function_bytes, sizeof(variant_function_bytes), bytes, sizeof(variant_bytes), budget, &owner) == SCHEMA_OK);
    memset(bytes, 0, sizeof(bytes));
    assert(vm_schema_function(owner, 0)->function == 7);
    assert(vm_schema_enum(owner, 0)->variant_count == 2 && !strcmp(vm_schema_variant(owner, 1)->name, "Some"));
    VMSchemaHandle *option = NULL, *some = NULL;
    assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &option) == SCHEMA_OK);
    assert(vm_schema_variant_payload(option, 1, 0, &some) == SCHEMA_OK &&
           some == vm_schema_handle_argument(option, 0));
    for (size_t n = 0; n < sizeof(variant_bytes); n++) wire_reject(budget, variant_bytes, n, SCHEMA_INVALID);
    for (size_t section = 0; section < 2; section++) {
        size_t length = section ? sizeof(variant_function_bytes) : sizeof(variant_schema_bytes);
        for (size_t n = 0; n < length; n++) {
            VMSchemaOwner *bad = owner;
            size_t before = vm_schema_budget_used(budget);
            assert(decode_schema_full(variant_schema_bytes, section ? sizeof(variant_schema_bytes) : n,
                variant_function_bytes, section ? n : sizeof(variant_function_bytes),
                variant_bytes, sizeof(variant_bytes), budget, &bad) == SCHEMA_INVALID);
            assert(!bad && vm_schema_budget_used(budget) == before);
        }
    }
    memcpy(bytes, variant_bytes, sizeof(variant_bytes)); bytes[sizeof(variant_bytes)] = 0;
    wire_reject(budget, bytes, sizeof(bytes), SCHEMA_INVALID);
    wire_reject(budget, NULL, 0, SCHEMA_INVALID);
    wire_reject(budget, variant_bytes, MAX_SCHEMA_VARIANT_SECTION + 1u, SCHEMA_LIMIT);
    const size_t bad_offsets[] = {15, 19, 23, 41, 47, 51, 55};
    const uint8_t bad_values[] = {1, 1, 3, 0, 1, 2, 4};
    for (size_t i = 0; i < sizeof(bad_offsets) / sizeof(*bad_offsets); i++) {
        memcpy(bytes, variant_bytes, sizeof(variant_bytes)); bytes[bad_offsets[i]] = bad_values[i];
        wire_reject(budget, bytes, sizeof(variant_bytes), SCHEMA_INVALID);
    }
    for (size_t i = 0; i < 3; i++) {
        memcpy(bytes, variant_bytes, sizeof(variant_bytes)); memset(bytes + i * 4, 255, 4);
        wire_reject(budget, bytes, sizeof(variant_bytes), SCHEMA_LIMIT);
    }
    vm_schema_owner_release(owner); vm_schema_handle_release(option);
    vm_schema_budget_close(budget); vm_schema_budget_release(budget);
    assert(vm_schema_handle_target(some) == SCHEMA_STR); vm_schema_handle_release(some);
}

static void sparse_variant_wire(void)
{
    /* Enum at declaration 0, record at 1, enum at 2. Binders are 2,0,1.
     * The last enum's Pair has two different payloads at a nonzero slice. */
    static const uint8_t base[] = {
        0,0,0,3, 0,0,0,6, 0,0,0,2, 0,0,0,0, 0,0,0,3,
        0, 0,0, 0,0, 0,1,'m', 0,1,'A', 0,0,0,2, 0,0,0,0, 0,0,0,0,
        0, 0,0, 0,0, 0,1,'m', 0,1,'R', 0,0,0,0, 0,0,0,0, 0,0,0,0,
        0, 0,0, 0,0, 0,1,'m', 0,1,'B', 0,0,0,1, 0,0,0,0, 0,0,0,0,
        0, 0,0,0,5, 255,255,255,255, 0,0,0,0, 0,0,0,0,
        0, 0,0,0,1, 255,255,255,255, 0,0,0,0, 0,0,0,0,
        2, 0,0,0,0, 0,0,0,1, 0,0,0,0, 0,0,0,0,
        2, 0,0,0,1, 0,0,0,1, 0,0,0,0, 0,0,0,0,
        1, 0,0,0,2, 255,255,255,255, 0,0,0,0, 0,0,0,2,
        2, 0,0,0,0, 0,0,0,2, 0,0,0,0, 0,0,0,0,
        0,0,0,0, 0,0,0,1,
        0,0,0,0, 0,0,0,2, 0,0,0,1
    };
    static const uint8_t functions[8] = {0};
    uint8_t variants[] = {
        0,0,0,2, 0,0,0,1, 0,0,0,3,
        0,0,0,0, 0,0,0,0, 0,0,0,0,
        0,0,0,2, 0,0,0,0, 0,0,0,1,
        0,4,'P','a','i','r', 0,0,0,1, 0,0,0,2,
        0,0,0,0, 0,0,0,2, 0,0,0,3
    };
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaOwner *owner = NULL;
    assert(decode_schema_full(base, sizeof(base), functions, sizeof(functions), variants,
        sizeof(variants), budget, &owner) == SCHEMA_OK);
    assert(vm_schema_enum(owner, 0)->variant_count == 0);
    assert(!vm_schema_enum(owner, 1));
    assert(vm_schema_enum(owner, 2)->variant_count == 1);
    VMSchemaHandle *pair = NULL, *first = NULL, *second = NULL;
    assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &pair) == SCHEMA_OK);
    assert(vm_schema_variant_payload(pair, 0, 0, &first) == SCHEMA_OK);
    assert(vm_schema_variant_payload(pair, 0, 1, &second) == SCHEMA_OK);
    assert(vm_schema_handle_target(first) == SCHEMA_STR);
    assert(vm_schema_handle_target(second) == SCHEMA_INT);
    vm_schema_handle_release(first); vm_schema_handle_release(second);
    vm_schema_handle_release(pair); vm_schema_owner_release(owner);
    /* Only the second payload becomes a foreign generic parameter. */
    variants[sizeof(variants) - 1] = 5;
    assert(decode_schema_full(base, sizeof(base), functions, sizeof(functions), variants,
        sizeof(variants), budget, &owner) == SCHEMA_INVALID && !owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void variant_value_limits(void)
{
    Variants f; fixture(&f);
    f.types[0].target = SCHEMA_NAT;
    size_t baseline = 0;
    for (size_t pass = 0; pass < 2; pass++) {
        VMSchemaBudget *budget = vm_schema_budget_create(pass ? baseline + sizeof(ExtendedValue) - 1 : SIZE_MAX); assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &f.input, NULL, &f.table, &status); assert(owner);
        VMSchemaHandle *from = NULL;
        assert(vm_schema_resolve(owner, 9, VM_SCHEMA_CLOSED, NULL, 0, &from) == SCHEMA_OK);
        baseline = vm_schema_budget_used(budget);
        Value *out = NULL;
        assert(vm_schema_variant_create(from, 0, NULL, 0, &out) == (pass ? SCHEMA_LIMIT : SCHEMA_OK));
        release(out); assert(vm_schema_budget_used(budget) == baseline);
        vm_schema_budget_close(budget); out = NULL;
        assert(vm_schema_variant_create(from, 0, NULL, 0, &out) == SCHEMA_CLOSED && !out);
        vm_schema_handle_release(from); vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    }
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &f.input, NULL, &f.table, &status); assert(owner);
    VMSchemaHandle *from = NULL, *to = NULL, *integer = NULL;
    assert(vm_schema_resolve(owner, 9, VM_SCHEMA_CLOSED, NULL, 0, &from) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &integer) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 6, 2, &integer, 1, &to) == SCHEMA_OK);
    Value *number = value_size(1), *value = NULL; assert(number);
    assert(vm_schema_variant_create(from, 1, &number, 1, &value) == SCHEMA_OK);
    for (size_t i = 0; i < 20; i++) {
        Value *array = value_sequence(V_ARRAY, &value, 1), *next = NULL; assert(array);
        assert(vm_schema_variant_create(from, 2, &array, 1, &next) == SCHEMA_OK);
        release(array); release(value); value = next;
        if (i == 2 || i == 19) {
            size_t before = vm_schema_budget_used(budget);
            Value *out = NULL;
            assert(vm_schema_convert(from, to, value, &out) == (i == 2 ? SCHEMA_OK : SCHEMA_LIMIT));
            if (i == 2) {
                bool matches = false;
                assert(out && value_equal(out, value) == VALUE_EQUAL);
                assert(vm_schema_runtime_check(to, out, &matches) == SCHEMA_OK && matches);
            } else assert(!out);
            release(out); assert(vm_schema_budget_used(budget) == before && value->refs == 1);
        }
    }
    release(value); release(number); vm_schema_handle_release(from); vm_schema_handle_release(to);
    vm_schema_handle_release(integer); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

void schema_variant_contracts(void)
{
    variant_value_limits();
    native_variants();
    variant_limits();
    variant_wire();
    sparse_variant_wire();
}
