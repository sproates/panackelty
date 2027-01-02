#include "typed_tcp_fixture.h"
#include "typed_filesystem_fixture.h"
#include "typed_console_process_fixture.h"
#include "typed_cpu_resources_fixture.h"
#include "typed_filesystem_staging_fixture.h"
#include "typed_invocation_services_fixture.h"
#include "typed_void_fixture.h"
#include "typed_compiler_helpers_fixture.h"
#include "typed_nested_fixture.h"
#include "typed_http_fixture.h"
#include "typed_http_transport_fixture.h"
#include "console_write.h"
#include "crawl_registry.h"
#include "typed_worker_fixture.h"
#include "scoped_worker_fixture.h"
#include "typed_callable_fixture.h"
#include "typed_closure_fixture.h"
#include "typed_state_fixture.h"
#include "typed_guard_fixture.h"
#include "typed_domain_guard_fixture.h"
#include "typed_arithmetic_guard_fixture.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "builtins.h"
#include "decode.h"
#include "digest.h"
#include "fault_injection.h"
#include "gzip_stream.h"
#include "host_capabilities.h"
#include "http_state.h"
#include "http_transport.h"
#include "numeric.h"
#include "render.h"
#include "state.h"
#include "schema.h"
#include "snapshot.h"
#include "schema_bytes.h"
#include "schema_variant_bytes.h"
#include "tasks.h"
#include "tcp.h"
#include "tcp_server.h"
#include "verify.h"
#include "vm.h"
#include "worker_service.h"

#include <arpa/inet.h>
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <stdio.h>

static Value *operand;
static uint8_t operation;
static Value *left, *right;
static size_t sweeps;
static bool schema_decode_contracts, schema_decode_bad_schema, schema_decode_bad_contract;
static unsigned variant_bad_section;

static void variant_decode_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    uint8_t base[sizeof(variant_schema_bytes)], functions[sizeof(variant_function_bytes)],
            variants[sizeof(variant_bytes)];
    memcpy(base, variant_schema_bytes, sizeof(base));
    memcpy(functions, variant_function_bytes, sizeof(functions));
    memcpy(variants, variant_bytes, sizeof(variants));
    if (variant_bad_section == 1) variants[41] = 0;
    if (variant_bad_section == 2) functions[28] = 255;
    if (variant_bad_section == 3) base[36] = 0;
    VMSchemaOwner *owner = NULL;
    VMSchemaStatus status = decode_schema_full(base, sizeof(base), functions, sizeof(functions),
        variants, sizeof(variants), budget, &owner);
    if (status == SCHEMA_OK) {
        assert(!variant_bad_section && !fault_triggered() && owner);
        assert(!strcmp(vm_schema_variant(owner, 1)->name, "Some"));
        vm_schema_owner_release(owner);
    } else {
        assert(!owner);
        assert(status == (fault_triggered() ? SCHEMA_NO_MEMORY : SCHEMA_INVALID));
        assert(fault_triggered() || variant_bad_section);
    }
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void schema_decode_preflight(void)
{
    fault_reset(0);
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    size_t baseline = fault_live();
    const uint32_t variant_limits[] = {VM_SCHEMA_MAX_DECLARATIONS, VM_SCHEMA_MAX_VARIANTS, VM_SCHEMA_MAX_PAYLOADS};
    for (size_t table = 0; table < 3; table++) {
        for (uint32_t extra = 0; extra < 2; extra++) {
            uint8_t bytes[12] = {0};
            uint32_t count = variant_limits[table] + extra;
            for (size_t j = 0; j < 4; j++) bytes[table * 4 + j] = (uint8_t)(count >> (24 - j * 8));
            VMSchemaOwner *owner = (VMSchemaOwner *)budget;
            fault_reset(1);
            assert(decode_schema_full(variant_schema_bytes, sizeof(variant_schema_bytes),
                variant_function_bytes, sizeof(variant_function_bytes), bytes, sizeof(bytes),
                budget, &owner) == (extra ? SCHEMA_LIMIT : SCHEMA_INVALID));
            assert(!owner && !fault_attempts() && !fault_triggered());
            assert(fault_live() == baseline && !vm_schema_budget_used(budget));
        }
    }
    for (size_t table = 0; table < 5; table++) {
        /* Every count is in range, but not even one entry fits after the header. */
        uint8_t bytes[20] = {0};
        bytes[table * 4 + 3] = 1;
        VMSchemaOwner *owner = (VMSchemaOwner *)budget;
        fault_reset(1);
        assert(decode_schema(bytes, sizeof(bytes), budget, &owner) == SCHEMA_INVALID);
        assert(!owner && !fault_attempts() && !fault_triggered());
        assert(fault_live() == baseline && !vm_schema_budget_used(budget));
    }
    for (size_t table = 0; table < 2; table++) {
        uint8_t bytes[8] = {0};
        bytes[table * 4 + 3] = 1;
        VMSchemaOwner *owner = (VMSchemaOwner *)budget;
        fault_reset(1);
        assert(decode_schema_with_functions(schema_bytes, sizeof(schema_bytes), bytes,
            sizeof(bytes), budget, &owner) == SCHEMA_INVALID);
        assert(!owner && !fault_attempts() && !fault_triggered());
        assert(fault_live() == baseline && !vm_schema_budget_used(budget));
        uint32_t maximum = table ? VM_SCHEMA_MAX_PARAMETERS : VM_SCHEMA_MAX_FUNCTIONS;
        for (uint32_t extra = 0; extra < 2; extra++) {
            uint32_t count = maximum + extra;
            bytes[table * 4] = (uint8_t)(count >> 24);
            bytes[table * 4 + 1] = (uint8_t)(count >> 16);
            bytes[table * 4 + 2] = (uint8_t)(count >> 8);
            bytes[table * 4 + 3] = (uint8_t)count;
            owner = (VMSchemaOwner *)budget;
            fault_reset(1);
            assert(decode_schema_with_functions(schema_bytes, sizeof(schema_bytes), bytes,
                sizeof(bytes), budget, &owner) == (extra ? SCHEMA_LIMIT : SCHEMA_INVALID));
            assert(!owner && !fault_attempts() && !fault_triggered());
            assert(fault_live() == baseline && !vm_schema_budget_used(budget));
        }
    }
    fault_reset(0);
    vm_schema_budget_release(budget);
}

static void schema_root_sharing_preflight(void)
{
    size_t sites = 0;
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        size_t baseline = fault_live();
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
            {SCHEMA_PARAMETER, 0, 0, 0, 0},
            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1}};
        uint32_t arguments[] = {0, 1, 3}, binder = 1;
        VMSchemaInput input = {.types = types, .type_count = 5, .arguments = arguments,
            .argument_count = 3, .binders = &binder, .binder_count = 1};
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
        size_t charge = vm_schema_budget_used(budget), live = fault_live();
        VMSchemaHandle *root = NULL, *again = NULL, *child = NULL;
        fault_reset(failure);
        status = vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &root);
        if (!failure) {
            sites = fault_attempts();
            assert(status == SCHEMA_OK && root && sites >= 3);
        } else {
            assert(status == SCHEMA_NO_MEMORY && !root && fault_triggered());
            assert(vm_schema_budget_used(budget) == charge && fault_live() == live);
            fault_reset(0);
            assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &root) == SCHEMA_OK);
        }
        size_t complete = vm_schema_budget_used(budget);
        fault_reset(1);
        assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == root);
        assert(!fault_attempts() && !fault_triggered() && vm_schema_budget_used(budget) == complete);
        /* The same expression as an internal child was not published. */
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &child) == SCHEMA_NO_MEMORY && !child);
        assert(fault_triggered() && vm_schema_budget_used(budget) == complete);
        fault_reset(0);
        vm_schema_handle_release(again); vm_schema_handle_release(root);
        assert(vm_schema_budget_used(budget) == charge && fault_live() == live);
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &child) == SCHEMA_OK);
        assert(vm_schema_resolve(owner, 4, 0, &child, 1, &root) == SCHEMA_OK);
        vm_schema_handle_release(child); vm_schema_handle_release(root);
        assert(vm_schema_budget_used(budget) == charge && fault_live() == live);
        fault_reset(1);
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &child) == SCHEMA_NO_MEMORY && !child);
        assert(fault_triggered());
        fault_reset(0);
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &child) == SCHEMA_OK);
        vm_schema_budget_close(budget); fault_reset(1);
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_CLOSED && !again);
        assert(!fault_attempts() && !fault_triggered());
        vm_schema_handle_release(child); vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
        fault_reset(0); assert(fault_live() == baseline);
    }
}

static void schema_shared_calls_preflight(void)
{
    size_t sites = 0;
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        size_t baseline = fault_live();
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        assert(budget);
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
                                {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
                                {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
                                {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
        /* Distinct roots preserve all partial parameter/result failure sites. */
        uint32_t argument = 0, binder = 0, parameters[] = {1, 2};
        VMSchemaInput input = {.types = types,
                               .type_count = 5,
                               .arguments = &argument,
                               .argument_count = 1,
                               .binders = &binder,
                               .binder_count = 1};
        VMSchemaFunction contract = {257, 0, 0, 2, 3, SCHEMA_PURE};
        VMSchemaFunctions functions = {&contract, 1, parameters, 2};
        VMSchemaStatus status;
        VMSchemaOwner *owner =
            vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
        assert(owner && status == SCHEMA_OK);
        size_t owner_charge = vm_schema_budget_used(budget), live = fault_live();
        VMSchemaCall *call = NULL, *again = NULL;
        fault_reset(failure);
        status = vm_schema_call_create(owner, 257, NULL, 0, &call);
        if (!failure) {
            sites = fault_attempts();
            assert(status == SCHEMA_OK && call && sites >= 5);
        } else {
            assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !call);
            assert(fault_live() == live && vm_schema_budget_used(budget) == owner_charge);
            /* Retry on the same owner catches prematurely published partial calls. */
            fault_reset(0);
            assert(vm_schema_call_create(owner, 257, NULL, 0, &call) == SCHEMA_OK);
        }
        size_t complete = vm_schema_budget_used(budget);
        assert(vm_schema_call_parameter(call, 0) && vm_schema_call_parameter(call, 1));
        assert(vm_schema_call_result(call));
        fault_reset(1);
        assert(vm_schema_call_create(owner, 257, NULL, 0, &again) == SCHEMA_OK && again == call);
        assert(!fault_attempts() && !fault_triggered());
        assert(vm_schema_budget_used(budget) == complete);
        VMSchemaHandle *result = NULL;
        assert(vm_schema_call_resolve(call, 3, &result) == SCHEMA_OK);
        assert(result == vm_schema_call_result(call));
        assert(!fault_attempts() && !fault_triggered());
        assert(vm_schema_budget_used(budget) == complete);
        vm_schema_handle_release(result);
        /* Equal but differently indexed expressions retain normal allocation failure. */
        assert(vm_schema_call_resolve(call, 4, &result) == SCHEMA_NO_MEMORY && !result);
        assert(fault_triggered() && vm_schema_budget_used(budget) == complete);
        fault_reset(0);
        assert(vm_schema_call_resolve(call, 4, &result) == SCHEMA_OK);
        assert(result != vm_schema_call_result(call));
        vm_schema_handle_release(result);
        assert(vm_schema_budget_used(budget) == complete);
        vm_schema_call_release(again);
        vm_schema_call_release(call);
        assert(vm_schema_budget_used(budget) == owner_charge && fault_live() == live);
        fault_reset(0);
        assert(vm_schema_call_create(owner, 257, NULL, 0, &call) == SCHEMA_OK);
        vm_schema_budget_close(budget);
        fault_reset(1);
        assert(vm_schema_call_create(owner, 257, NULL, 0, &again) == SCHEMA_CLOSED && !again);
        assert(!fault_attempts() && !fault_triggered());
        fault_reset(0);
        vm_schema_owner_release(owner);
        assert(vm_schema_call_function(call)->function == 257);
        vm_schema_call_release(call);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        assert(fault_live() == baseline);
    }
}

static void schema_shallow_preflight(void)
{
    for (uint32_t expression = 4; expression <= 5; expression++) {
        fault_reset(0);
        size_t baseline = fault_live();
        uint32_t binder = 1;
        uint32_t arguments[] = {0, 0, 1, 2, 2, 0, 1, 2, 0, 0, 1, 2, 2, 0, 1, 2, 2};
        VMSchemaType types[] = {{SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_PARAMETER, 0, 0, 0, 0},
                                {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 8},
                                {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 8, 9}};
        VMSchemaInput input = {.types = types,
                               .type_count = 6,
                               .arguments = arguments,
                               .argument_count = 17,
                               .binders = &binder,
                               .binder_count = 1};
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
        assert(owner);
        VMSchemaHandle *nat = NULL, *root = NULL;
        assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
        size_t before = vm_schema_budget_used(budget), live = fault_live();
        for (size_t failure = 0; failure <= 3; failure++) {
            fault_reset(failure);
            status = vm_schema_resolve(owner, expression, 0, &nat, 1, &root);
            if (!failure) {
                /* Two distinct host expression IDs, then the parent. Repeated
                 * IDs must not introduce extra allocations or owned leaf refs. */
                assert(status == SCHEMA_OK && root && fault_attempts() == 3);
            } else {
                assert(status == SCHEMA_NO_MEMORY && !root && fault_triggered());
                assert(vm_schema_budget_used(budget) == before && fault_live() == live);
                fault_reset(0);
                assert(vm_schema_resolve(owner, expression, 0, &nat, 1, &root) == SCHEMA_OK);
            }
            vm_schema_handle_release(root);
            assert(vm_schema_budget_used(budget) == before && fault_live() == live);
        }
        for (size_t failure = 0; failure <= 2; failure++) {
            fault_reset(failure);
            status = vm_schema_resolve(owner, expression, VM_SCHEMA_CLOSED, NULL, 0, &root);
            /* The first-use host leaves precede the invalid parameter binder. */
            assert(status == (failure ? SCHEMA_NO_MEMORY : SCHEMA_INVALID) && !root);
            assert(fault_triggered() == (failure != 0));
            if (!failure) {
                assert(fault_attempts() == 2);
            }
            assert(vm_schema_budget_used(budget) == before && fault_live() == live);
        }
        fault_reset(0);
        vm_schema_handle_release(nat);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        assert(fault_live() == baseline);
    }
}

static void schema_scalar_preflight(void)
{
    fault_reset(0);
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
                           {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t argument = 0;
    VMSchemaInput input = {.types = types, .type_count = 2, .arguments = &argument, .argument_count = 1};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    VMSchemaHandle *handle = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
    Value *nat = value_size(1); assert(nat);
    VMSchemaHandle *array_type = NULL;
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &array_type) == SCHEMA_OK);
    Value *array = value_sequence(V_ARRAY, &nat, 1); assert(array);
    size_t before = vm_schema_budget_used(budget), live = fault_live();
    fault_reset(1);
    assert(vm_schema_scalar_accepts(handle, nat));
    assert(!vm_schema_scalar_accepts(handle, value_void()));
    bool matches = false;
    assert(vm_schema_structural_check(handle, nat, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_structural_check(handle, value_void(), &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_structural_check(array_type, array, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_handle_equal(handle, handle, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_handle_equal(array_type, array_type, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_structural_check(NULL, nat, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_structural_check(handle, NULL, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_handle_equal(NULL, handle, &matches) == SCHEMA_INVALID && !matches);
    assert(!fault_attempts() && !fault_triggered());
    assert(vm_schema_budget_used(budget) == before && fault_live() == live && nat->refs == 2);
    fault_reset(0);
    release(array); release(nat); vm_schema_handle_release(array_type);
    vm_schema_handle_release(handle); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void schema_empty_array_preflight(void)
{
    for (unsigned cache = 0; cache < 3; cache++) {
        fault_reset(0);
        uint32_t binder = 0, argument = 0;
        VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "empty", "Container", 0, 0, 1, false};
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                               {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
                               {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0}};
        VMSchemaField field = {"items", 1};
        VMSchemaInput input = {&record, 1, types, 3, &argument, 1, &field, 1, &binder, 1};
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
        assert(owner);
        VMSchemaHandle *parent = NULL, *held = NULL;
        assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_OK);
        if (cache)
            assert(vm_schema_resolve(owner, cache == 1 ? 0 : 1, VM_SCHEMA_CLOSED,
                                     NULL, 0, &held) == SCHEMA_OK);
        Value *empty = value_sequence(V_ARRAY, NULL, 0);
        assert(empty);
        size_t used = vm_schema_budget_used(budget), live = fault_live();
        fault_reset(1);
        bool matches = false;
        assert(vm_schema_record_fields_check(parent, &empty, 1, &matches) == SCHEMA_OK && matches);
        assert(!fault_attempts() && !fault_triggered());
        assert(vm_schema_budget_used(budget) == used && fault_live() == live && empty->refs == 1);
        vm_schema_budget_close(budget);
        assert(vm_schema_record_fields_check(parent, &empty, 1, &matches) == SCHEMA_CLOSED && !matches);
        assert(!fault_attempts() && !fault_triggered());
        fault_reset(0);
        release(empty);
        vm_schema_handle_release(held);
        vm_schema_handle_release(parent);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        assert(!fault_live());
    }
}

static void schema_binder_capacity_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    uint32_t binders[VM_SCHEMA_MAX_BINDERS] = {0};
    binders[VM_SCHEMA_MAX_BINDERS - 1] = 1;
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, VM_SCHEMA_MAX_BINDERS - 1, 0, 0}};
    VMSchemaInput input = {.types = types, .type_count = 2,
        .binders = binders, .binder_count = VM_SCHEMA_MAX_BINDERS};
    VMSchemaFunction function = {0, VM_SCHEMA_MAX_BINDERS - 1, 0, 0, 1, SCHEMA_PURE};
    VMSchemaFunctions functions = {&function, 1, NULL, 0};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    VMSchemaHandle *natural = NULL; VMSchemaCall *call = NULL;
    if (!owner) { assert(fault_triggered() && status == SCHEMA_NO_MEMORY); goto done; }
    if (vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &natural) != SCHEMA_OK ||
        vm_schema_call_create(owner, 0, &natural, 1, &call) != SCHEMA_OK) {
        assert(fault_triggered()); goto done;
    }
    assert(!fault_triggered() && vm_schema_call_result(call) == natural);
 done:
    vm_schema_call_release(call); vm_schema_handle_release(natural); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void schema_decode_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    VMSchemaOwner *owner = NULL;
    uint8_t bytes[SCHEMA_FUNCTION_FIXTURE_SIZE];
    uint8_t contracts[sizeof(schema_function_bytes)];
    memcpy(contracts, schema_function_bytes, sizeof(contracts));
    if (schema_decode_bad_contract) contracts[28] = 255;
    schema_function_fixture(bytes);
    if (schema_decode_bad_schema) bytes[34] = 0;
    VMSchemaStatus status = schema_decode_contracts ?
        decode_schema_with_functions(bytes, sizeof(bytes), contracts,
            sizeof(contracts), budget, &owner) :
        decode_schema(schema_bytes, sizeof(schema_bytes), budget, &owner);
    if (status != SCHEMA_OK) {
        assert(!owner);
        if (fault_triggered()) assert(status == SCHEMA_NO_MEMORY);
        else assert((schema_decode_bad_schema || schema_decode_bad_contract) && status == SCHEMA_INVALID);
        assert(!vm_schema_budget_used(budget));
    } else {
        assert(!schema_decode_bad_schema && !schema_decode_bad_contract);
        assert(!fault_triggered() && owner);
        assert(!strcmp(vm_schema_record(owner, 0)->name, "Box"));
        if (schema_decode_contracts) assert(vm_schema_function(owner, 0)->function == 7);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
    }
    vm_schema_budget_release(budget);
}

static void schema_leaf_sharing_preflight(VMSchemaTypeKind kind)
{
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "main.panack", "Marker", 0, 0, 0, false};
    VMSchemaType types[] = {{kind, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t binder = 0, argument = 0;
    VMSchemaInput input = {&record, 1, types, 2, &argument, 1, NULL, 0, &binder, 1};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    VMSchemaHandle *first = NULL, *alias = NULL, *array = NULL;
    size_t owner_charge = vm_schema_owner_charge(owner), live = fault_live();
    // The leaf allocation succeeds, then its parent allocation fails.
    fault_reset(2);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_NO_MEMORY && !array);
    assert(fault_triggered() && vm_schema_budget_used(budget) == owner_charge && fault_live() == live);
    fault_reset(0);
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
    size_t used = vm_schema_budget_used(budget); live = fault_live();
    fault_reset(1);
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &alias) == SCHEMA_OK && alias == first);
    assert(!fault_attempts() && !fault_triggered());
    assert(vm_schema_budget_used(budget) == used && fault_live() == live);
    fault_reset(0);
    vm_schema_handle_release(alias); vm_schema_handle_release(first);
    assert(vm_schema_budget_used(budget) == owner_charge);
    // The dead weak slot must not be reused after final release.
    fault_reset(1);
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_NO_MEMORY && !first);
    assert(fault_triggered() && vm_schema_budget_used(budget) == owner_charge);
    fault_reset(0);
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
    vm_schema_handle_release(first); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void schema_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(65536);
    if (!budget) { assert(fault_triggered()); return; }
    uint32_t binders[] = {1, 0}, argument = 0;
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1}};
    VMSchemaField field = {"name", 0};
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "main.panack", "Item", 0, 0, 1, false};
    VMSchemaInput input = {&record, 1, types, 2, &argument, 1, &field, 1, binders, 2};
    uint32_t parameter = 1;
    VMSchemaFunction function = {0, 1, 0, 1, 0, SCHEMA_PURE};
    VMSchemaFunctions functions = {&function, 1, &parameter, 1};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    if (!owner) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        return;
    }
    assert(status == SCHEMA_OK && vm_schema_budget_used(budget) == vm_schema_owner_charge(owner));
    assert(vm_schema_function(owner, 0)->effect == SCHEMA_PURE);
    VMSchemaHandle *handle = NULL;
    status = vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &handle);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !handle);
        assert(vm_schema_budget_used(budget) == vm_schema_owner_charge(owner));
        vm_schema_owner_release(owner);
        vm_schema_budget_release(budget);
        return;
    }
    size_t before_field = vm_schema_budget_used(budget);
    Value text = {.refs = 1, .kind = V_STR};
    Value *fields[] = {&text};
    bool matches = false;
    status = vm_schema_record_fields_check(handle, fields, 1, &matches);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !matches);
        assert(vm_schema_budget_used(budget) == before_field);
        vm_schema_handle_release(handle); vm_schema_owner_release(owner);
        vm_schema_budget_release(budget);
        return;
    }
    assert(matches && !fault_triggered() && text.refs == 1);
    assert(vm_schema_budget_used(budget) == before_field);
    VMSchemaHandle *member = NULL;
    status = vm_schema_record_field(handle, 0, &member);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !member);
        assert(vm_schema_budget_used(budget) == before_field);
        vm_schema_handle_release(handle); vm_schema_owner_release(owner);
        vm_schema_budget_release(budget);
        return;
    }
    assert(!fault_triggered() && vm_schema_handle_target(member) == SCHEMA_STR);
    vm_schema_handle_release(member);
    assert(vm_schema_owner_retain(owner));
    Program program = {.schema_owner = owner};
    free_program(&program);
    vm_schema_budget_close(budget);
    vm_schema_budget_release(budget);
    assert(!strcmp(vm_schema_record(owner, 0)->name, "Item"));
    vm_schema_owner_release(owner);
    assert(vm_schema_handle_target(vm_schema_handle_argument(handle, 0)) == SCHEMA_STR);
    vm_schema_handle_release(handle);
}

static void schema_collection_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 1, 2}
    };
    uint32_t arguments[] = {0, 0, 1};
    VMSchemaInput input = {.types = types, .type_count = 3, .arguments = arguments, .argument_count = 3};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
    if (!owner) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        return;
    }
    VMSchemaHandle *map = NULL;
    status = vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &map);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !map);
        assert(vm_schema_budget_used(budget) == vm_schema_owner_charge(owner));
        vm_schema_owner_release(owner); vm_schema_budget_release(budget);
        return;
    }
    assert(!fault_triggered());
    VMSchemaHandle *array = vm_schema_handle_argument(map, 1);
    assert(vm_schema_handle_retain(array));
    vm_schema_owner_release(owner); vm_schema_budget_close(budget); vm_schema_budget_release(budget);
    vm_schema_handle_release(map);
    assert(vm_schema_handle_kind(array) == SCHEMA_COLLECTION && vm_schema_handle_target(array) == SCHEMA_ARRAY);
    assert(vm_schema_handle_target(vm_schema_handle_argument(array, 0)) == SCHEMA_STR);
    vm_schema_handle_release(array);
}

static void schema_call_preflight(void)
{
    size_t limit = SIZE_MAX;
    for (size_t pass = 0; pass < 2; pass++) {
        fault_reset(0);
        VMSchemaBudget *budget = vm_schema_budget_create(limit);
        assert(budget);
        uint8_t bytes[SCHEMA_FUNCTION_FIXTURE_SIZE];
        schema_function_fixture(bytes);
        VMSchemaOwner *owner = NULL;
        assert(decode_schema_with_functions(bytes, sizeof(bytes), schema_function_bytes,
            sizeof(schema_function_bytes), budget, &owner) == SCHEMA_OK);
        VMSchemaHandle *text = NULL;
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
        size_t before = vm_schema_budget_used(budget), live = fault_live();
        if (pass == 0) limit = before;
        else {
            assert(before == limit);
            VMSchemaCall *call = (VMSchemaCall *)budget;
            fault_reset(1);
            assert(vm_schema_call_create(owner, 7, &text, 1, &call) == SCHEMA_LIMIT && !call);
            assert(!fault_attempts() && !fault_triggered() && fault_live() == live);
            assert(vm_schema_budget_used(budget) == before);
        }
        fault_reset(0);
        vm_schema_handle_release(text); vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    }
}

static void schema_maximum_call_failures(void)
{
    size_t sites = 0;
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        size_t baseline = fault_live();
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        assert(budget);
        uint32_t binder = VM_SCHEMA_MAX_ARITY, argument = 1, parameters[] = {2, 2};
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_PARAMETER, VM_SCHEMA_MAX_ARITY - 1, 0, 0, 0},
                                {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
        VMSchemaInput input = {.types = types,
                               .type_count = 3,
                               .arguments = &argument,
                               .argument_count = 1,
                               .binders = &binder,
                               .binder_count = 1};
        VMSchemaFunction function = {257, 0, 0, 2, 2, SCHEMA_PURE};
        VMSchemaFunctions functions = {&function, 1, parameters, 2};
        VMSchemaStatus status;
        VMSchemaOwner *owner =
            vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
        assert(owner);
        VMSchemaHandle *nat = NULL;
        assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
        VMSchemaHandle *arguments[VM_SCHEMA_MAX_ARITY];
        for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
            arguments[i] = nat;
        }
        size_t before = vm_schema_budget_used(budget), live = fault_live();
        VMSchemaCall *call = (VMSchemaCall *)budget;
        arguments[VM_SCHEMA_MAX_ARITY - 1] = NULL;
        fault_reset(1);
        assert(vm_schema_call_create(owner, 257, arguments, VM_SCHEMA_MAX_ARITY, &call) ==
                   SCHEMA_INVALID &&
               !call);
        assert(!fault_attempts() && !fault_triggered() && fault_live() == live);
        arguments[VM_SCHEMA_MAX_ARITY - 1] = nat;
        fault_reset(failure);
        status = vm_schema_call_create(owner, 257, arguments, VM_SCHEMA_MAX_ARITY, &call);
        if (!failure) {
            assert(status == SCHEMA_OK && call);
            sites = fault_attempts();
            assert(sites >= 4); /* Call, two parameters and result. */
        } else {
            assert(status == SCHEMA_NO_MEMORY && !call && fault_triggered());
            assert(vm_schema_budget_used(budget) == before && fault_live() == live);
            fault_reset(0);
            assert(vm_schema_call_create(owner, 257, arguments, VM_SCHEMA_MAX_ARITY, &call) ==
                   SCHEMA_OK);
        }
        for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
            assert(vm_schema_call_generic(call, i) == nat);
        }
        assert(vm_schema_handle_argument(vm_schema_call_parameter(call, 0), 0) == nat);
        assert(vm_schema_handle_argument(vm_schema_call_parameter(call, 1), 0) == nat);
        assert(vm_schema_handle_argument(vm_schema_call_result(call), 0) == nat);
        vm_schema_call_release(call);
        assert(vm_schema_budget_used(budget) == before && fault_live() == live);
        fault_reset(0);
        vm_schema_handle_release(nat);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        assert(fault_live() == baseline);
    }
}

static void schema_call_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    uint8_t bytes[SCHEMA_FUNCTION_FIXTURE_SIZE];
    schema_function_fixture(bytes);
    VMSchemaOwner *owner = NULL;
    VMSchemaStatus status = decode_schema_with_functions(bytes, sizeof(bytes),
        schema_function_bytes, sizeof(schema_function_bytes), budget, &owner);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
        return;
    }
    VMSchemaHandle *text = NULL;
    status = vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &text);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !text);
        assert(vm_schema_budget_used(budget) == vm_schema_owner_charge(owner));
        vm_schema_owner_release(owner);
        vm_schema_budget_release(budget);
        return;
    }
    size_t before = vm_schema_budget_used(budget);
    VMSchemaCall *call = NULL;
    status = vm_schema_call_create(owner, 7, &text, 1, &call);
    if (status != SCHEMA_OK) {
        assert(fault_triggered() && status == SCHEMA_NO_MEMORY && !call);
        assert(vm_schema_budget_used(budget) == before);
        vm_schema_handle_release(text);
        vm_schema_owner_release(owner);
        vm_schema_budget_release(budget);
        return;
    }
    assert(!fault_triggered() && vm_schema_call_generic(call, 0) == text);
    VMSchemaHandle *escaped = vm_schema_call_parameter(call, 1);
    assert(vm_schema_handle_retain(escaped));
    vm_schema_handle_release(text);
    Program program = {.schema_owner = owner};
    free_program(&program);
    vm_schema_budget_close(budget);
    vm_schema_budget_release(budget);
    assert(vm_schema_handle_target(vm_schema_call_result(call)) == SCHEMA_NAT);
    vm_schema_call_release(call);
    assert(vm_schema_handle_target(vm_schema_handle_argument(escaped, 0)) == SCHEMA_STR);
    vm_schema_handle_release(escaped);
}
static Value *index_fixture;
static uint8_t argument_count;
static bool argument_indirect, argument_underflow;

static size_t literal_budget;
static uint8_t literal_tag;
static void literal_cache_allocations(void)
{
    uint32_t limb = 123;
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = literal_tag,
        .number = {.sign = 1, .len = 1, .limbs = &limb}, .exponent = -2,
        .text = "cached", .text_length = 6}},
        {.op = OP_RETURN}};
    Function fn = {.name = "main", .ins = code, .ins_count = 2};
    Program program = {.functions = &fn, .count = 1};
    const char *error = NULL;
    if (!verify(&program, &error)) { assert(fault_triggered() && error); return; }
    VM vm = {.program = &program};
    VMExecution *run = vm_execution_create(&vm, &fn, NULL, NULL, NULL, &error);
    if (!run) { assert(fault_triggered() && error); return; }
    VMExecutionStatus result = vm_execution_advance(run, literal_budget);
    if (fault_triggered()) assert(result == VM_TRAPPED && vm.error);
    else assert(result == (literal_budget == 1 ? VM_YIELDED : VM_COMPLETED));
    assert(vm_execution_destroy(run));
}

static void empty_array_allocations(void)
{
    Instruction code[] = {{.op = OP_MAKE_ARRAY}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .ins = code, .ins_count = 2};
    Program program = {.functions = &fn, .count = 1};
    VM vm = {.program = &program};
    Value *result = execute(&vm, &fn, NULL);
    if (fault_triggered()) {
        assert(!result && vm.error);
    } else {
        assert(result && !vm.error && result->kind == V_ARRAY && !result->as.sequence.count);
    }
    release(result);
}

static void call_argument_allocations(void)
{
    char *params[] = {"a", "b", "c", "d", "e", "f", "g", "h", "i"};
    Instruction code[12] = {0};
    size_t used = 0;
    if (argument_indirect) code[used++] = (Instruction){.op = OP_CONST,
        .constant = {.tag = 3, .text = "target", .text_length = 6}};
    for (size_t i = 0; i < argument_count; i++) {
        code[used++] = (Instruction){.op = OP_CONST,
            .constant = {.tag = 4, .boolean = i + 1 == argument_count}};
    }
    if (argument_underflow) code[used - 1] = (Instruction){.op = OP_JUMP, .target = (uint32_t)used};
    code[used++] = (Instruction){.op = argument_indirect ? OP_CALL_VALUE : OP_CALL,
        .name = "target", .arity = argument_count};
    code[used++] = (Instruction){.op = OP_RETURN};
    Instruction target[] = {{.op = OP_LOAD, .name = params[argument_count - 1]}, {.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .ins = code, .ins_count = used},
        {.name = "target", .params = params, .param_count = argument_count, .ins = target, .ins_count = 2}};
    Program program = {.functions = functions, .count = 2};
    const char *error = NULL;
    if (!verify(&program, &error)) {
        assert(fault_triggered() && error);
        return;
    }
    VM vm = {.program = &program};
    Value *result = execute(&vm, &functions[0], NULL);
    if (fault_triggered() || argument_underflow) {
        assert(!result && vm.error);
    } else {
        assert(result && !vm.error && result->kind == V_BOOL && result->as.boolean);
    }
    release(result);
}

static size_t constructor_count;
static bool constructor_typed, constructor_variant, constructor_underflow;

static void constructor_operand_allocations(void)
{
    enum { MAX_MEMBERS = 16 };

    char labels[MAX_MEMBERS][12], *names[MAX_MEMBERS];
    uint32_t limbs[MAX_MEMBERS], payloads[MAX_MEMBERS] = {0};
    VMSchemaField fields[MAX_MEMBERS];
    Instruction code[MAX_MEMBERS + 2] = {0};
    for (size_t i = 0; i < constructor_count; i++) {
        snprintf(labels[i], sizeof(labels[i]), "field%zu", i);
        names[i] = labels[i];
        fields[i] = (VMSchemaField){names[i], 0};
        limbs[i] = (uint32_t)i + 1;
        code[i] = (Instruction){
            .op = OP_CONST,
            .constant = {.tag = 0, .number = {.sign = 1, .len = 1, .limbs = &limbs[i]}}};
    }
    /* A valid jump leaves one operand missing at runtime, including on the heap path. */
    if (constructor_underflow) {
        code[constructor_count - 1] =
            (Instruction){.op = OP_JUMP, .target = (uint32_t)constructor_count};
    }
    code[constructor_count] = (Instruction){
        .op = constructor_typed ? (constructor_variant ? OP_TYPED_VARIANT : OP_TYPED_RECORD)
                                : (constructor_variant ? OP_MAKE_VARIANT : OP_MAKE_RECORD),
        .name = constructor_variant ? "Choice" : "Box",
        .name2 = "Item",
        .items = names,
        .count = constructor_count,
        .target = 1};
    code[constructor_count + 1] = (Instruction){.op = OP_RETURN};
    Function function = {
        .name = "main", .pure = true, .ins = code, .ins_count = constructor_count + 2};
    Program program = {.functions = &function, .count = 1};
    VMSchemaBudget *budget = NULL;
    Value *result = NULL;
    if (constructor_typed) {
        uint32_t binders[] = {0, 0};
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0}};
        VMSchemaRecord record = {SCHEMA_STANDALONE,
                                 "",
                                 "",
                                 "fixture.panack",
                                 constructor_variant ? "Choice" : "Box",
                                 0,
                                 0,
                                 constructor_variant ? 0 : constructor_count, false};
        VMSchemaInput input = {&record, 1, types,  2,
                               NULL,    0, fields, constructor_variant ? 0 : constructor_count,
                               binders, 2};
        VMSchemaEnum group = {0, 0, 1};
        VMSchemaVariant choice = {"Item", 0, constructor_count};
        VMSchemaVariants variants = {&group, 1, &choice, 1, payloads, constructor_count};
        VMSchemaFunction contract = {0, 1, 0, 0, 1, SCHEMA_PURE};
        VMSchemaFunctions functions = {&contract, 1, NULL, 0};
        budget = vm_schema_budget_create(SIZE_MAX);
        if (!budget) {
            assert(fault_triggered());
            return;
        }
        VMSchemaStatus status;
        program.schema_owner = vm_schema_owner_create_full(
            budget, &input, &functions, constructor_variant ? &variants : NULL, &status);
        if (!program.schema_owner) {
            assert(fault_triggered() && status == SCHEMA_NO_MEMORY);
            goto done;
        }
        program.typed_version = 10;
    }
    const char *error = NULL;
    if (!verify(&program, &error)) {
        assert(fault_triggered() && error);
        goto done;
    }
    VM vm = {.program = &program};
    result = execute(&vm, &function, NULL);
    if (fault_triggered() || constructor_underflow) {
        assert(!result && vm.error);
        if (!fault_triggered()) {
            assert(!strcmp(vm.error, "VM trap: operand stack underflow"));
        }
    } else {
        assert(result && !vm.error);
        assert(result->kind == (constructor_variant ? V_VARIANT : V_RECORD));
        assert(result->as.named.count == constructor_count);
        assert(!strcmp(result->as.named.name, constructor_variant ? "Item" : "Box"));
        assert((value_schema(result) != NULL) == constructor_typed);
        for (size_t i = 0; i < constructor_count; i++) {
            Value *member = result->as.named.values[i];
            size_t number = 0;
            assert(member && member->refs == 1 && value_index(member, &number) && number == i + 1);
            if (!constructor_variant) {
                assert(!strcmp(result->as.named.names[i], names[i]));
            }
        }
    }
done:
    vm_schema_owner_release(program.schema_owner);
    release(result);
    if (budget) {
        assert(vm_schema_budget_used(budget) == 0);
    }
    vm_schema_budget_release(budget);
}

static void collection_index_allocations(void)
{
    Value *set = value_sequence(V_SET, index_fixture->as.sequence.items, index_fixture->as.sequence.count);
    if (!set) {
        assert(fault_triggered());
        return;
    }
    for (size_t i = 0; i < 10; i++) {
        /* Index allocation failure is optional: lookup must still succeed. */
        assert(value_collection_find(set, index_fixture->as.sequence.items[i]) == i);
    }
    if (fault_triggered()) assert(!set->as.sequence.index);
    else assert(set->as.sequence.index);
    release(set);
}

/* Discover each operation's successful allocation count, then fail every site.
 * One final successful run also checks that failures did not corrupt inputs.
 */
static void sweep(const char *name, void (*operation_fn)(void))
{
    size_t baseline = fault_live();
    fault_reset(0);
    operation_fn();
    size_t count = fault_attempts();
    assert(fault_live() == baseline);
    for (size_t failure = 1; failure <= count; failure++) {
        if (getenv("PANACK_FAULT_TRACE")) {
            fprintf(stderr, "fault: %s allocation %zu/%zu\n", name, failure, count);
        }
        fault_reset(failure);
        operation_fn();
        assert(fault_triggered());
        if (fault_live() != baseline) {
            fprintf(stderr, "leak: %s allocation %zu: baseline %zu, live %zu\n", name, failure,
                    baseline, fault_live());
            abort();
        }
        sweeps++;
    }
    fault_reset(0);
    operation_fn();
    assert(fault_live() == baseline);
}

static ScopedWorkerFixture scoped_fixture;
static Value *scoped_context;
static bool scoped_error_case;
static void scoped_owner_allocations(void)
{
    VM vm={.program=&scoped_fixture.program}; const char *error=NULL;
    VMScopedLimits limits={2,3,1048576,64,256,UINT64_MAX};
    VMWorkerScope *scope=vm_worker_scope_create(&vm,limits,SCOPE_ISOLATE,&error);
    if (!scope) { assert(error && fault_triggered()); return; }
    VMScopedTask body, task;
    VMScopedResult admitted=vm_worker_scope_start(scope,&scoped_fixture.functions[0],scoped_context,NULL,0,&body);
    if (admitted==SCOPED_OK) {
        VMSchemaHandle *types[]={scoped_fixture.nat,scoped_fixture.nat};
        admitted=vm_worker_scope_spawn(scope,&scoped_fixture.functions[1],scoped_context,types,2,&task);
        if (admitted==SCOPED_OK) {
            VMScopedJoin claim;
            assert(vm_worker_scope_join_begin(scope,body,task,&claim)==SCOPED_WAITING);
            assert(vm_worker_scope_pump(scope,0,4));
            Value *payload=NULL;
            VMScopedResult joined=vm_worker_scope_join_take(scope,claim,&payload);
            if (!fault_triggered()) assert(joined==(scoped_error_case?SCOPED_FAILED:SCOPED_OK) && payload);
            release(payload);
            assert(vm_worker_scope_pump(scope,0,SCOPED_BODY_STEPS*2));
            if (!fault_triggered()) assert(vm_worker_scope_status(scope)==(scoped_error_case?SCOPE_BODY_FAILED:SCOPE_SUCCEEDED));
        } else assert(fault_triggered() && admitted==SCOPED_NO_MEMORY);
    } else assert(fault_triggered() && admitted==SCOPED_NO_MEMORY);
    vm_worker_scope_destroy(scope);
}
static void scoped_capability_allocations(void)
{
    VM vm={.program=&scoped_fixture.program}; const char *error=NULL;
    VMScopedLimits limits={2,3,1048576,64,256,UINT64_MAX};
    VMWorkerScope *scope=vm_worker_scope_create(&vm,limits,SCOPE_ISOLATE,&error);
    if (!scope) { assert(error && fault_triggered()); return; }
    Value *scope_value=NULL,*task_value=NULL,*copied=NULL;
    VMSnapshotBudget *snapshots=NULL;
    VMScopedTask body, task;
    VMScopedResult status=vm_worker_scope_capability(scope,scoped_fixture.scope,&scope_value);
    if (status!=SCOPED_OK) { assert(fault_triggered()); goto done; }
    status=vm_worker_scope_start(scope,&scoped_fixture.functions[0],scoped_context,NULL,0,&body);
    if (status!=SCOPED_OK) { assert(fault_triggered()); goto done; }
    VMSchemaHandle *types[]={scoped_fixture.nat,scoped_fixture.nat};
    status=vm_worker_scope_spawn(scope,&scoped_fixture.functions[1],scoped_context,types,2,&task);
    if (status!=SCOPED_OK) { assert(fault_triggered()); goto done; }
    status=vm_worker_scope_task_capability(scope,task,scoped_fixture.task,&task_value);
    if (status!=SCOPED_OK) { assert(fault_triggered()); goto done; }
    snapshots=vm_snapshot_budget_create(65536,16,64);
    if (!snapshots) { assert(fault_triggered()); goto done; }
    VMSnapshotStatus copied_status=vm_snapshot_create_scoped(snapshots,scoped_fixture.task,task_value,body.owner,&copied);
    if (!fault_triggered()) assert(copied_status==SNAPSHOT_OK && copied && copied!=task_value);
    release(copied); copied=NULL;
    assert(vm_snapshot_budget_used(snapshots)==0);
done:
    vm_snapshot_budget_release(snapshots);
    vm_worker_scope_destroy(scope);
    /* Tokens retain schemas, never a dangling owner pointer. */
    release(scope_value); release(task_value);
}

static void scoped_owner_sweeps(void)
{
    fault_reset(0); assert(scoped_fixture_init(&scoped_fixture));
    for (size_t mode=0; mode<2; mode++) {
        scoped_error_case=mode!=0;
        scoped_context=scoped_fixture_value(&scoped_fixture,scoped_error_case); assert(scoped_context);
        sweep("scoped owner lifecycle",scoped_owner_allocations);
        sweep("scoped capability transfer",scoped_capability_allocations);
        release(scoped_context);
    }
    scoped_fixture_destroy(&scoped_fixture);
}

static Value *http_values[6];
static void routed_state_allocations(void)
{
    VM vm = {0};
    const Builtin *create = builtin("http_state_create");
    const Builtin *registration = builtin("http_state_register");
    Value *state = create->call(&vm, create->name, http_values);
    if (state) {
        Value *args[] = {state, http_values[3], http_values[4], http_values[5]};
        Value *result = registration->call(&vm, registration->name, args);
        if (!fault_triggered()) assert(result && state->as.http_state->route_count == 1);
        release(result);
    }
    release(state);
    VMHttpWriter *writer = http_writer_create();
    if (!fault_triggered()) assert(writer && writer->headers);
    http_writer_free(writer);
    /* Allocation failure must never be reclassified as a recoverable request fault. */
    assert(vm.fault_kind != VM_FAULT_REQUEST);
}

static void decode_program(void)
{
    /* identity(value) { LOAD value; RETURN }, plus main with a decimal constant.
     * Names, parameters, instructions, decimal digits and bigint limbs allocate.
     */
    const uint8_t bytes[] = {
        0x50, 0x41, 0x4e, 0x41, 0x43, 0x4b, 0x42, 0x43, 0x00, 0x00, 0x0a, 0x00, 0x02, 0x00, 0x00, 0x00,
        0x4f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x0c, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0xff, 0xff, 0xff, 0xff,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
        0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x69, 0x64, 0x65, 0x6e,
        0x74, 0x69, 0x74, 0x79, 0x01, 0x01, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x00, 0x00, 0x00,
        0x02, 0x01, 0x00, 0x05, 0x76, 0x61, 0x6c, 0x75, 0x65, 0x14, 0x00, 0x04, 0x6d, 0x61, 0x69, 0x6e,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x02, 0x00, 0xff, 0xfe, 0x00, 0x03, 0x12, 0x3f, 0x14,
    };
    Program program;
    const char *error = NULL;
    bool decoded = decode(bytes, sizeof(bytes), &program, &error);
    bool verified = decoded && verify(&program, &error);
    if (!fault_triggered()) {
        assert(decoded && verified);
    } else {
        assert(!verified && error);
        assert(!program.resolved_locals);
    }
    free_program(&program);
    free_program(&program);
}

static size_t task_finish_mode;

static void task_lifetimes(void)
{
    char *params[] = {"value"};
    Instruction code[] = {{.op = OP_LOAD, .name = "value"},
                          {.op = OP_CALL, .name = "print", .arity = 1},
                          {.op = OP_STORE, .name = "first"},
                          {.op = OP_LOAD, .name = "value"},
                          {.op = OP_CALL, .name = "print", .arity = 1},
                          {.op = OP_RETURN}};
    Function function = {
        .name = "main", .params = params, .param_count = 1, .ins = code, .ins_count = 6};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    const char *error;
    VMTasks *tasks = vm_tasks_create(&vm, 2, 2, &error);
    if (tasks) {
        VMTaskId parent =
            vm_tasks_spawn(tasks, (VMTaskId){0}, &function, &operand, UINT64_MAX, &error);
        if (parent.slot) {
            VMTaskId child = vm_tasks_spawn(tasks, parent, &function, &operand, UINT64_MAX, &error);
            if (child.slot) {
                assert(vm_tasks_pump(tasks, 0, 100));
                if (task_finish_mode != 3) {
                    for (size_t round = 0; round < 2; round++) {
                        VMTaskId ids[] = {parent, child};
                        for (size_t i = 0; i < 2; i++) {
                            VMOperationId operation;
                            Value *input;
                            if (vm_tasks_pending(tasks, ids[i], &operation, &input)) {
                                assert(input == operand);
                                assert(vm_tasks_complete(tasks, operation,
                                                         task_finish_mode == 2 ? "fake failure"
                                                                               : NULL));
                            }
                        }
                        if (task_finish_mode == 1) {
                            assert(vm_tasks_cancel(tasks, parent));
                        }
                        assert(vm_tasks_pump(tasks, 0, 100));
                    }
                    if (!fault_triggered()) {
                        assert(vm_tasks_status(tasks, parent) ==
                               (task_finish_mode == 0   ? TASK_COMPLETED
                                : task_finish_mode == 1 ? TASK_CANCELLED
                                                        : TASK_TRAPPED));
                    }
                    assert(vm_tasks_stats(tasks).registered == vm_tasks_stats(tasks).released);
                }
            } else {
                assert(fault_triggered() && error);
            }
        } else {
            assert(fault_triggered() && error);
        }
        assert(vm_tasks_destroy(tasks));
    } else {
        assert(fault_triggered() && error);
    }
    assert(operand->refs == 1);
}

static void reusable_task_lifetimes(void)
{
    char *params[] = {"value"};
    Instruction code[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
    Function function = {.name = "main", .params = params, .param_count = 1, .ins = code, .ins_count = 2};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    const char *error = NULL;
    VMTasks *tasks = vm_tasks_create_reusable(&vm, 1, 1, &error);
    if (tasks) {
        VMTaskId previous = {0};
        for (size_t i = 0; i < 3; i++) {
            VMTaskId task = vm_tasks_spawn(tasks, (VMTaskId){0}, &function, &operand, UINT64_MAX, &error);
            if (!task.slot) { assert(fault_triggered() && error); break; }
            assert(!previous.slot || !vm_tasks_cancel(tasks, previous));
            assert(vm_tasks_pump(tasks, 0, 8));
            if (!fault_triggered()) assert(vm_tasks_status(tasks, task) == TASK_COMPLETED);
            Value *saved = retain(vm_tasks_result(tasks, task));
            assert(vm_tasks_retire(tasks, task));
            if (!fault_triggered()) assert(saved == operand);
            release(saved);
            previous = task;
            if (fault_triggered()) break;
        }
        assert(vm_tasks_destroy(tasks));
    } else { assert(fault_triggered() && error); }
    assert(operand->refs == 1);
}

static void async_lifetimes(void)
{
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = 4}},
                          {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                          {.op = OP_STORE, .name = "first"},
                          {.op = OP_CONST, .constant = {.tag = 4}},
                          {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                          {.op = OP_RETURN}};
    Function function = {.name = "read", .is_async = true, .ins = code, .ins_count = 6};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    const char *error;
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    if (tasks) {
        VMTaskId task = vm_tasks_spawn(tasks, (VMTaskId){0}, &function, NULL, UINT64_MAX, &error);
        if (task.slot) {
            assert(vm_tasks_pump(tasks, 0, 100));
            for (size_t round = 0; round < 2; round++) {
                VMOperationId operation;
                Value *input;
                if (vm_tasks_pending(tasks, task, &operation, &input)) {
                    Value *result = task_finish_mode == 2 ? value_size(42) : vm_fake_read_result(false);
                    if (result) {
                        assert(vm_tasks_complete_read(tasks, operation, result));
                        release(result);
                        if (task_finish_mode == 1) {
                            assert(vm_tasks_cancel(tasks, task));
                        }
                        if (task_finish_mode != 3) {
                            assert(vm_tasks_pump(tasks, 0, 100));
                        }
                    } else { assert(fault_triggered()); break; }
                }
                if (task_finish_mode == 3) {
                    break;
                }
            }
            if (!fault_triggered()) {
                assert(vm_tasks_status(tasks, task) ==
                       (task_finish_mode == 0 ? TASK_COMPLETED :
                        task_finish_mode == 1 ? TASK_CANCELLED :
                        task_finish_mode == 2 ? TASK_TRAPPED : TASK_WAITING));
            }
        } else { assert(fault_triggered() && error); }
        assert(vm_tasks_destroy(tasks));
    } else { assert(fault_triggered() && error); }
}

static void construct_record(void)
{
    char *fields[] = {"first", "second"};
    Value *items[] = {operand, operand};
    Value *result = named_value(V_RECORD, "Pair", fields, items, 2);
    if (!fault_triggered()) {
        assert(result && operand->refs == 3);
    } else {
        assert(!result);
    }
    release(result);
    assert(operand->refs == 1);
}

static void construct_array(void)
{
    Value *items[] = {operand, operand};
    Value *result = value_sequence(V_ARRAY, items, 2);
    if (!fault_triggered()) {
        assert(result && operand->refs == 3);
    } else {
        assert(!result);
    }
    release(result);
    assert(operand->refs == 1);
}

static Value *closure_fixture;
static Value *construction_arguments[3];
static void construct_checked_closure(void)
{
    const Builtin *constructor = builtin("$intrinsic_closure");
    Function target = {.name = "body", .param_count = 81};
    Program program = {.functions = &target, .count = 1};
    VM vm = {.program = &program};
    Value *result = constructor->call(&vm, constructor->name, construction_arguments);
    if (fault_triggered()) assert(!result && vm.error);
    else assert(result && !vm.error && result->as.named.count == 80);
    release(result);
    for (size_t i = 0; i < 80; i++) assert(closure_fixture->as.sequence.items[i]->refs == 2);
}

static Value *invocation_fixture;
static bool host_invocation;
static void invoke_closure(void)
{
    char *entry_params[] = {"callback"};
    char *params[] = {"a", "b", "c", "d", "e", "f", "g", "h", "i"};
    size_t count = invocation_fixture->as.named.count;
    Instruction code[] = {{.op = OP_LOAD, .name = "callback"},
                          {.op = OP_CALL_VALUE}, {.op = OP_RETURN}};
    Instruction main_code[] = {{.op = OP_CONST, .constant = {.tag = 4}}, {.op = OP_RETURN}};
    Instruction body[] = {{.op = OP_LOAD, .name = params[count - 1]}, {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "invoke", .params = entry_params, .param_count = 1, .ins = code, .ins_count = 3},
        {.name = "main", .ins = main_code, .ins_count = 2},
        {.name = "target", .params = params, .param_count = count, .ins = body, .ins_count = 2,
         .is_async = host_invocation}};
    Program program = {.functions = functions, .count = 3};
    const char *error = NULL;
    if (!verify(&program, &error)) { assert(fault_triggered() && error); return; }
    VM vm = {.program = &program};
    if (host_invocation) {
        VMCallable callable = vm_resolve_callable(&vm, invocation_fixture, 0);
        VMExecution *run = vm_execution_create_callable_async(&vm, callable, NULL, 0, NULL, NULL, &error);
        if (!run) assert(fault_triggered() && error);
        else {
            VMExecutionStatus result = vm_execution_advance(run, 10);
            if (fault_triggered()) assert(result == VM_TRAPPED && vm.error);
            else assert(result == VM_COMPLETED &&
                        vm_execution_result(run) == invocation_fixture->as.named.values[count - 1]);
            assert(vm_execution_destroy(run));
        }
    } else {
        Value *result = execute(&vm, &functions[0], &invocation_fixture);
        if (fault_triggered()) assert(!result && vm.error);
        else assert(result == invocation_fixture->as.named.values[count - 1] && !vm.error);
        release(result);
    }
    assert(invocation_fixture->refs == 1);
    for (size_t i = 0; i < count; i++) assert(invocation_fixture->as.named.values[i]->refs == 2);
}

static void construct_closure(void)
{
    size_t refs = closure_fixture->refs;
    CaptureCheck status;
    Value *result = value_closure("capturing-body", &closure_fixture, 1, &status);
    assert((result != NULL) == !fault_triggered());
    assert(status == (result ? CAPTURE_ALLOWED : CAPTURE_OUT_OF_MEMORY));
    release(result);
    assert(closure_fixture->refs == refs);
}

static Value *append_base, *append_item;

static void append_array(void)
{
    size_t count = append_base->as.sequence.count;
    size_t refs = append_item->refs;
    Value *first = count ? append_base->as.sequence.items[0] : NULL;
    Value *result = value_array_append(append_base, append_item);
    assert((result != NULL) == !fault_triggered());
    assert(append_base->as.sequence.count == count);
    assert(!count || append_base->as.sequence.items[0] == first);
    if (result) {
        assert(result->as.sequence.count == count + 1);
        assert(result->as.sequence.items[count] == append_item);
    }
    release(result);
    assert(append_item->refs == refs);
}

static void append_failures(void)
{
    append_item = operand;
    append_base = value_sequence(V_ARRAY, NULL, 0);
    assert(append_base);
    sweep("append empty", append_array);
    Value *next = value_array_append(append_base, operand);
    assert(next);
    release(append_base);
    append_base = next;
    sweep("append spare capacity", append_array);
    Value *extension = value_array_append(append_base, operand);
    assert(extension);
    sweep("append shared prefix", append_array);
    release(extension);
    char *names[] = {"snapshot"};
    append_item = named_value(V_RECORD, "Box", names, &append_base, 1);
    assert(append_item);
    sweep("append nested alias", append_array);
    release(append_item);
    append_item = operand;
    for (size_t i = 1; i < 8; i++) {
        next = value_array_append(append_base, operand);
        assert(next);
        release(append_base);
        append_base = next;
    }
    sweep("append capacity growth", append_array);
    release(append_base);
    assert(operand->refs == 1);
}

static void construct_text(void)
{
    Value *result = value_data(V_STR, (const uint8_t *)"hello", 5);
    assert((result != NULL) == !fault_triggered());
    release(result);
}

static void concatenate_text(void)
{
    Value *result = value_data_join(V_STR, (const uint8_t *)"hello", 5,
                                   (const uint8_t *)"world", 5);
    assert((result != NULL) == !fault_triggered());
    release(result);
}

static void concatenate_cached_text(void)
{
    Value *result = value_string_concat(left, right);
    assert((result != NULL) == !fault_triggered());
    release(result);
    assert(left->refs == 1 && right->refs == 1);
}

static void indexed_frame_reuse(void)
{
    /* A return followed by a call of the same size can reuse storage only
     * within one advance. A yield must leave no spare allocation behind. */
    fault_reset(0);
    size_t baseline = fault_live();
    char *params[] = {"value"};
    Instruction main_code[] = {{.op = OP_CONST, .constant = {.tag = 5}}, {.op = OP_RETURN}};
    Instruction twice[] = {{.op = OP_LOAD, .name = "value"},
                           {.op = OP_CALL, .name = "unchanged", .arity = 1},
                           {.op = OP_CALL, .name = "unchanged", .arity = 1},
                           {.op = OP_RETURN}};
    Instruction identity[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 2},
                            {.name = "twice", .params = params, .param_count = 1,
                             .ins = twice, .ins_count = 4},
                            {.name = "unchanged", .params = params, .param_count = 1,
                             .ins = identity, .ins_count = 2}};
    Program program = {.functions = functions, .count = 3};
    const char *error = NULL;
    assert(verify(&program, &error) && program.resolved_locals);
    Value *value = value_new(V_BOOL);
    assert(value);
    size_t combined = 0;
    for (unsigned split = 0; split < 2; split++) {
        VM vm = {.program = &program};
        VMExecution *run = vm_execution_create(&vm, &functions[1], &value, NULL, NULL, &error);
        assert(run && !error && value->refs == 2);
        size_t active = fault_live();
        fault_reset(0);
        if (split) {
            assert(vm_execution_advance(run, 4) == VM_YIELDED);
            assert(fault_live() == active && value->refs == 3);
        }
        assert(vm_execution_advance(run, split ? 3 : 7) == VM_YIELDED);
        assert(fault_live() == active && value->refs == 3);
        if (split) assert(fault_attempts() == combined + 1);
        else combined = fault_attempts();
        assert(vm_execution_advance(run, 1) == VM_COMPLETED);
        assert(vm_execution_result(run) == value && value->refs == 2);
        assert(vm_execution_destroy(run) && value->refs == 1);
    }
    release(value);
    assert(fault_live() == baseline);
}

static void indexed_locals_allocations(void)
{
    Instruction instructions[] = {
        {.op = OP_CONST, .constant = {.tag = 4, .boolean = true}},
        {.op = OP_STORE, .name = "value"}, {.op = OP_LOAD, .name = "value"},
        {.op = OP_STORE, .name = "copy"}, {.op = OP_LOAD, .name = "copy"},
        {.op = OP_CALL, .name = "start", .arity = 1},
        {.op = OP_CALL, .name = "read", .arity = 1},
        {.op = OP_RETURN}};
    char *params[] = {"argument"};
    /* The reader has a live local and a nonempty stack at both growth
     * allocations. A failed growth must leave both available to unwind. */
    Instruction reader[66];
    for (size_t i = 0; i < 33; i++)
        reader[i] = (Instruction){.op = OP_LOAD, .name = "argument"};
    for (size_t i = 33; i < 65; i++) reader[i] = (Instruction){.op = OP_POP};
    reader[65] = (Instruction){.op = OP_RETURN};
    /* Reuse the first callee's initial block before growing the stack. */
    Instruction pass[] = {{.op = OP_LOAD, .name = "argument"}, {.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .ins = instructions, .ins_count = 8},
                            {.name = "read", .params = params, .param_count = 1,
                             .ins = reader, .ins_count = 66},
                            {.name = "start", .params = params, .param_count = 1,
                             .ins = pass, .ins_count = 2}};
    Program program = {.functions = functions, .count = 3};
    const char *error = NULL;
    if (!verify(&program, &error)) {
        assert(fault_triggered() && error && !program.resolved_locals && !program.resolved_calls);
        return;
    }
    VM vm = {.program = &program};
    Value *result = execute(&vm, &functions[0], NULL);
    if (fault_triggered()) {
        assert(!result && vm.error);
    } else {
        assert(result && !vm.error && result->kind == V_BOOL && result->as.boolean);
    }
    release(result);
}

static void concatenate_array(void)
{
    Value *result = value_array_concat(left, left);
    assert((result != NULL) == !fault_triggered());
    release(result);
}

static void concatenation_faults(void)
{
    fault_reset(0);
    sweep("concatenate text", concatenate_text);
    left = value_data(V_STR, (const uint8_t *)"hello", 5);
    right = value_data(V_STR, (const uint8_t *)"\xce\xbb", 2);
    assert(left && right);
    sweep("concatenate cached text", concatenate_cached_text);
    release(left);
    release(right);
    right = NULL;
    Value *item = value_size(7);
    assert(item);
    left = value_sequence(V_ARRAY, &item, 1);
    assert(left);
    sweep("concatenate shared array", concatenate_array);
    assert(item->refs == 2 && left->refs == 1);
    release(left);
    release(item);
    left = NULL;
}

static Value *format_arguments[3];
static void decimal_formatting(void)
{
    VM vm = {0};
    Value *result = builtin_call(&vm, "format_decimal_numeric", format_arguments);
    if (fault_triggered()) assert(!result);
    else assert(result && result->kind == V_STR && !vm.error);
    release(result);
    for (size_t i = 0; i < 3; i++) assert(format_arguments[i]->refs == 1);
}

static void arithmetic(void)
{
    const char *error = NULL;
    Value *result = binary_value(operation, left, right, &error);
    if (!fault_triggered()) {
        assert(result && !error);
    } else {
        assert(!result);
    }
    release(result);
    assert(left->refs == 1 && right->refs == 1);
}

static Value *integer(const char *digits)
{
    PnBigInt number = {0};
    assert(pn_big_from_digits(&number, digits, strlen(digits), 1));
    Value *result = value_big(V_INT, &number);
    pn_big_free(&number);
    assert(result);
    return result;
}

static void frames(void)
{
    /* Grow both stack and locals past their first two capacity boundaries,
     * overwrite existing locals, then leave references on the stack at return.
     */
    char names[40][16];
    char *parameters[] = {"argument"};
    Instruction instructions[164] = {0};
    size_t at = 0;
    for (size_t i = 0; i < 40; i++) {
        instructions[at++] = (Instruction){.op = OP_LOAD, .name = "argument"};
    }
    for (size_t i = 0; i < 40; i++) {
        snprintf(names[i], sizeof(names[i]), "local%zu", i);
        instructions[at++] = (Instruction){.op = OP_STORE, .name = names[i]};
    }
    for (size_t i = 0; i < 40; i++) {
        instructions[at++] = (Instruction){.op = OP_LOAD, .name = "argument"};
        instructions[at++] = (Instruction){.op = OP_STORE, .name = names[i]};
    }
    instructions[at++] = (Instruction){.op = OP_LOAD, .name = "argument"};
    instructions[at++] = (Instruction){.op = OP_LOAD, .name = "argument"};
    instructions[at++] = (Instruction){.op = OP_RETURN};
    Function function = {.name = "main",
                         .params = parameters,
                         .param_count = 1,
                         .ins = instructions,
                         .ins_count = at};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    Value *result = execute(&vm, &function, &operand);
    if (!fault_triggered()) {
        assert(result == operand && !vm.error);
    } else {
        assert(!result && vm.error);
    }
    release(result);
    assert(operand->refs == 1);
}

static bool resumable_stop, resumable_trap;

static void resumable_frames(void)
{
    enum { DEPTH = 20 };
    Function functions[DEPTH];
    Instruction code[DEPTH][3];
    char names[DEPTH][16];
    char *params[] = {"value"};
    for (size_t i = 0; i < DEPTH; i++) {
        snprintf(names[i], sizeof(names[i]), "fn%zu", i);
        code[i][0] = (Instruction){.op = OP_LOAD, .name = "value"};
        code[i][1] = (Instruction){.op = OP_CALL, .name = names[i + (i + 1 < DEPTH)], .arity = 1};
        code[i][2] = (Instruction){.op = OP_RETURN};
        functions[i] = (Function){.name = names[i], .params = params, .param_count = 1,
                                  .ins = code[i], .ins_count = 3};
    }
    code[DEPTH - 1][1].op = resumable_trap ? OP_MATCH_FAIL : OP_RETURN;
    Program program = {.functions = functions, .count = DEPTH};
    VMFailure failure = {0};
    VM vm = {.program = &program, .failure = &failure};
    const char *error;
    VMExecution *run = vm_execution_create(&vm, functions, &operand, NULL, NULL, &error);
    if (run) {
        VMExecutionStatus status = VM_YIELDED;
        size_t steps = 0;
        while (status == VM_YIELDED && (!resumable_stop || steps < 2 * (DEPTH - 1))) {
            status = vm_execution_advance(run, 1);
            steps++;
        }
        if (fault_triggered()) {
            assert(status == VM_TRAPPED && vm.error);
            size_t instruction = steps - 1;
            size_t expected_function = instruction < 2 * DEPTH
                ? instruction / 2 : 3 * DEPTH - 2 - instruction;
            size_t expected_pc = instruction < 2 * DEPTH ? instruction % 2 : 2;
            assert(failure.origin_available && failure.count);
            assert(failure.frames[0].function == expected_function);
            assert(failure.frames[0].instruction == expected_pc);
        } else if (resumable_stop) {
            assert(status == VM_YIELDED && operand->refs == DEPTH + 1);
        } else if (resumable_trap) {
            assert(status == VM_TRAPPED && vm.error);
        } else {
            assert(status == VM_COMPLETED && vm_execution_result(run) == operand);
        }
        assert(failure.captured == (status == VM_TRAPPED));
        for (size_t i = 0; i < failure.count; i++) {
            assert(failure.frames[i].function < DEPTH);
            assert(failure.frames[i].instruction < 3);
        }
        assert(vm_execution_destroy(run));
    } else {
        assert(fault_triggered() && error);
        assert(failure.captured && !failure.count);
    }
    assert(!vm.execution && operand->refs == 1);
}

static Value *decimal(const char *digits, int exponent)
{
    PnBigInt coefficient = {0};
    assert(pn_big_from_digits(&coefficient, digits, strlen(digits), 1));
    Value *result = value_decimal(&coefficient, exponent);
    assert(result);
    return result;
}

static Value *process_inputs[7];
static const char *process_name = "process_run";

static void process_operation(void)
{
    VM vm = {0};
    Value *result = builtin_call(&vm, process_name, process_inputs);
    if (!fault_triggered()) {
        assert(result && !strcmp(result->as.named.name, "Ok"));
        Value *output = result->as.named.values[0]->as.named.values[2];
        assert(output->as.bytes.length == 7 && !memcmp(output->as.bytes.data, "payload", 7));
    } else if (result) {
        assert(!strcmp(result->as.named.name, "Error"));
    }
    release(result);
    assert(!fault_descriptors() && !fault_children());
}

static void host_failures(void)
{
    process_inputs[0] = value_data(V_PATH, (const uint8_t *)"/bin/cat", 8);
    process_inputs[1] = value_sequence(V_ARRAY, NULL, 0);
    process_inputs[2] = value_data(V_BYTES, (const uint8_t *)"payload", 7);
    process_inputs[3] = value_data(V_PATH, (const uint8_t *)"/", 1);
    process_inputs[4] = value_sequence(V_ARRAY, NULL, 0);
    process_inputs[5] = value_size(3000000000ULL);
    process_inputs[5]->kind = V_DURATION;
    process_inputs[6] = value_size(1024);
    sweep("process", process_operation);
    process_name = "process_run_isolated";
    sweep("isolated process", process_operation);
    process_name = "process_run";

    const char *calls[] = {"clock_gettime", "pipe", "fork", "poll", "read", "write"};
    for (size_t i = 0; i < sizeof(calls) / sizeof(*calls); i++) {
        size_t occurrences = !strcmp(calls[i], "pipe")            ? 5
                             : !strcmp(calls[i], "clock_gettime") ? 3
                                                                  : 1;
        for (size_t occurrence = 1; occurrence <= occurrences; occurrence++) {
            size_t baseline = fault_live();
            fault_reset(0);
            fault_syscall(calls[i], occurrence, EIO);
            process_operation();
            assert(fault_triggered() && fault_live() == baseline);
        }
    }
    /* Interrupted polling and pipe I/O must recover without losing bytes. */
    const char *interrupted[] = {"poll", "read", "write"};
    for (size_t i = 0; i < 3; i++) {
        fault_reset(0);
        fault_syscall(interrupted[i], 1, EINTR);
        VM vm = {0};
        Value *result = builtin_call(&vm, "process_run", process_inputs);
        assert(fault_triggered() && result && !strcmp(result->as.named.name, "Ok"));
        Value *output = result->as.named.values[0]->as.named.values[2];
        assert(output->as.bytes.length == 7 && !memcmp(output->as.bytes.data, "payload", 7));
        release(result);
        assert(!fault_descriptors() && !fault_children());
    }
    /* EPERM is recoverable only when the requested group actually exists.
     * Other errors and a wrong group must still fail, preserving errno. */
    for (int mode = 1; mode <= 3; mode++) {
        fault_reset(0);
        size_t baseline = fault_live();
        fault_process_group(mode);
        VM group_vm = {0};
        Value *result = builtin_call(&group_vm, "process_run", process_inputs);
        assert(result);
        if (mode == 1) {
            assert(!strcmp(result->as.named.name, "Ok"));
            Value *output = result->as.named.values[0]->as.named.values[2];
            assert(output->as.bytes.length == 7 && !memcmp(output->as.bytes.data, "payload", 7));
        } else {
            assert(!strcmp(result->as.named.name, "Error"));
            Value *detail = result->as.named.values[0];
            Value *code = detail->as.named.values[1];
            assert(code->as.bytes.length == 13 && !memcmp(code->as.bytes.data, "launch_failed", 13));
            Value *expected_errno = value_size(mode == 3 ? EIO : EPERM);
            assert(value_equal(detail->as.named.values[2], expected_errno));
            release(expected_errno);
        }
        release(result);
        assert(fault_live() == baseline && !fault_descriptors() && !fault_children());
    }
    fault_reset(0);
    for (size_t i = 0; i < 7; i++) {
        release(process_inputs[i]);
    }

    fault_reset(0);
    VM vm = {0};
    fault_syscall("clock_gettime", 1, EIO);
    Value *result = builtin_call(&vm, "instant_now", NULL);
    assert(fault_triggered() && result && !strcmp(result->as.named.name, "Error"));
    assert(!strcmp(result->as.named.values[0]->as.named.name, "ClockUnavailable"));
    release(result);

    fault_reset(0);
    Instruction clock_code[] = {{.op = OP_AWAIT_CALL, .name = "instant_now_async"},
                                {.op = OP_RETURN}};
    Function clock_fn = {.name = "read_clock", .is_async = true, .ins = clock_code, .ins_count = 2};
    Program clock_program = {.functions = &clock_fn, .count = 1};
    VM clock_vm = {.program = &clock_program};
    const char *clock_error = NULL;
    VMExecution *clock_run = vm_execution_create_async(&clock_vm, &clock_fn, NULL, NULL, NULL, &clock_error);
    assert(clock_run && !clock_error);
    fault_syscall("clock_gettime", 1, EIO);
    assert(vm_execution_advance(clock_run, 10) == VM_COMPLETED);
    result = vm_execution_result(clock_run);
    assert(fault_triggered() && result && !strcmp(result->as.named.name, "Error"));
    assert(!strcmp(result->as.named.values[0]->as.named.name, "ClockUnavailable"));
    assert(vm_execution_destroy(clock_run));

    Value *timer_duration = value_size(1000000000);
    timer_duration->kind = V_DURATION;
    uint64_t deadline;
    for (size_t mode = 0; mode < 2; mode++) {
        fault_reset(0);
        fault_syscall("clock_gettime", 1, EIO);
        bool pending = mode ? !host_sleep_poll(0, &result)
                            : host_sleep_start(&vm, timer_duration, &deadline, &result);
        assert(!pending && fault_triggered() && result);
        assert(!strcmp(result->as.named.name, "Error"));
        release(result);
    }
    fault_reset(0);
    release(timer_duration);
    size_t timer_baseline = fault_live();
    fault_reset(1);
    assert(host_sleep_poll(0, &result));
    assert(fault_triggered() && !result && fault_live() == timer_baseline);
    fault_reset(0);

    Value *duration = value_size(0);
    duration->kind = V_DURATION;
    for (size_t i = 0; i < 2; i++) {
        fault_reset(0);
        fault_syscall("nanosleep", 1, i ? EIO : EINTR);
        result = builtin_call(&vm, "host_sleep", &duration);
        assert(fault_triggered() && result);
        assert(!strcmp(result->as.named.name, i ? "Error" : "Ok"));
        release(result);
    }
    release(duration);
    fault_reset(0);
}

static Value *file_inputs[2];
static const char *file_operation;

static void file_call(void)
{
    VM vm = {0};
    Value *result = builtin_call(&vm, file_operation, file_inputs);
    if (!fault_triggered()) {
        assert(result && !strcmp(result->as.named.name, "Ok"));
    } else if (result) {
        assert(!strcmp(result->as.named.name, "Error"));
    }
    release(result);
    assert(!fault_descriptors());
}

static void filesystem_failures(void)
{
    char path[] = "/tmp/panack-vm-fault-XXXXXX";
    int fd = mkstemp(path);
    assert(fd >= 0 && write(fd, "data", 4) == 4 && !close(fd));
    file_inputs[0] = value_data(V_PATH, (const uint8_t *)path, strlen(path));
    file_inputs[1] = value_size(1024);
    file_operation = "fs_read";
    sweep("filesystem read", file_call);
    const char *read_calls[] = {"open", "fstat", "read"};
    for (size_t i = 0; i < 3; i++) {
        size_t baseline = fault_live();
        fault_reset(0);
        fault_syscall(read_calls[i], 1, EACCES);
        file_call();
        assert(fault_triggered() && baseline == fault_live());
    }
    fault_reset(0);
    release(file_inputs[1]);
    file_inputs[1] = value_data(V_BYTES, (const uint8_t *)"data", 4);
    file_operation = "fs_write";
    sweep("filesystem write", file_call);
    const char *write_calls[] = {"open", "fstat", "ftruncate", "write"};
    for (size_t i = 0; i < 4; i++) {
        size_t baseline = fault_live();
        fault_reset(0);
        fault_syscall(write_calls[i], 1, EIO);
        file_call();
        assert(fault_triggered() && baseline == fault_live());
    }
    fault_reset(0);
    release(file_inputs[0]);
    release(file_inputs[1]);
    assert(!unlink(path));
}

static Value *nested_inputs[2];
static const char *nested_builtin;

static void nested_call(void)
{
    VM vm = {0};
    Value *result = builtin_call(&vm, nested_builtin, nested_inputs);
    if (!fault_triggered()) {
        assert(result && result->kind == V_VOID && !vm.error);
    } else {
        assert(!result);
    }
    release(result);
}

static void nested_failures(void)
{
    /* Child main returns command_args(), exercising borrowed argument lifetimes. */
    NestedBytes child = typed_nested_child(0);
    Value *argument = value_data(V_STR, (const uint8_t *)"argument", 8);
    nested_inputs[0] = value_data(V_BYTES, child.data, child.length);
    nested_inputs[1] = value_sequence(V_ARRAY, &argument, 1);
    release(argument);
    nested_builtin = "run_bytecode";
    sweep("nested bytecode", nested_call);
    nested_builtin = "run_bytecode_args";
    sweep("nested arguments", nested_call);
    release(nested_inputs[0]);
    release(nested_inputs[1]);
}

static uint8_t *artifact;
static size_t artifact_length;
static Program loaded;
static bool expect_trap;

static void decode_artifact(void)
{
    Program program;
    const char *error = NULL;
    bool ok = decode(artifact, artifact_length, &program, &error);
    bool verified = ok && verify(&program, &error);
    if (!fault_triggered()) {
        assert(ok && verified);
    } else {
        assert(!verified && error);
        assert(!program.resolved_locals);
    }
    free_program(&program);
}

static void execute_artifact(void)
{
    VM vm = {.program = &loaded};
    Value *result = execute(&vm, program_function(&loaded, "main"), NULL);
    if (fault_triggered() || expect_trap) {
        assert(!result && vm.error);
    } else {
        size_t value;
        assert(result && !vm.error && value_index(result, &value) && value == 42);
    }
    release(result);
}

static void check_artifact(const char *mode, const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 65536 && !fseek(file, 0, SEEK_SET));
    artifact_length = (size_t)length;
    artifact = malloc(artifact_length);
    assert(artifact && fread(artifact, 1, artifact_length, file) == artifact_length);
    assert(!fclose(file));
    if (!strcmp(mode, "decode")) {
        sweep("rich decode", decode_artifact);
    } else {
        const char *error = NULL;
        assert(decode(artifact, artifact_length, &loaded, &error) && verify(&loaded, &error));
        expect_trap = !strcmp(mode, "trap");
        sweep("rich execute", execute_artifact);
        free_program(&loaded);
    }
    free(artifact);
    assert(!fault_live());
    printf("native fault contracts: %zu allocation failures checked\n", sweeps);
}


static void tcp_allocations(void)
{
    Value *args[] = {value_data(V_STR, (const uint8_t *)"127.0.0.1", 9),
        value_size(1), value_data(V_BYTES, (const uint8_t *)"x", 1),
        value_size(16), value_size(1)};
    bool valid = true;
    for (size_t i = 0; i < 5; i++) if (!args[i]) valid = false;
    if (valid) {
        VMTcpExchange *exchange = tcp_exchange_start(args);
        if (exchange) {
            while (!tcp_exchange_poll(exchange, 1)) {}
            tcp_exchange_destroy(exchange);
        }
    }
    for (size_t i = 0; i < 5; i++) release(args[i]);
    assert(fault_descriptors() == 0);
}

static bool cpu_gzip;
static unsigned cpu_mode;
static void cpu_resource_allocations(void)
{
    static const uint8_t compressed[] = {31,139,8,0,0,0,0,0,0,3,203,72,205,201,201,7,0,134,166,16,54,5,0,0,0};
    VM vm = {0};
    Value *data = value_data(V_BYTES, cpu_gzip ? compressed : (const uint8_t *)"abc", cpu_gzip ? sizeof(compressed) : 3);
    Value *limit = value_size(100);
    if (data && limit) {
        Value *opened = cpu_gzip ? gzip_resource_call(&vm, "gzip_decoder_create", &limit)
                                : digest_resource_call(&vm, "sha256_create", NULL);
        if (opened && !strcmp(opened->as.named.name, "Ok")) {
            Value *args[] = {opened->as.named.values[0], data, value_bool(true)};
            if (cpu_mode == 0) {
                release(cpu_gzip ? gzip_resource_call(&vm, "gzip_decoder_close", args)
                                 : digest_resource_call(&vm, "sha256_close", args));
            } else if (cpu_mode == 1) {
                release(cpu_gzip ? gzip_resource_call(&vm, "gzip_decoder_decode", args)
                                 : digest_resource_call(&vm, "sha256_update", args));
            } else if (!cpu_gzip) {
                release(digest_resource_call(&vm, "sha256_finish", args));
            }
        }
        digest_destroy(&vm); gzip_stream_destroy(&vm);
        release(opened); // Resource values outlive their invocation table.
    }
    release(data); release(limit);
}

static void hash_allocations(void)
{
    VM vm = {0};
    Value *data = value_data(V_BYTES, (const uint8_t *)"abc", 3);
    if (data) release(digest_hash_call(&vm, "sha256_hash", &data));
    release(data);
}

static void cpu_resource_faults(void)
{
    sweep("pure SHA-256", hash_allocations);
    for (unsigned kind = 0; kind < 2; kind++) {
        cpu_gzip = kind == 1;
        for (cpu_mode = 0; cpu_mode < 3; cpu_mode++) sweep("typed digest/gzip", cpu_resource_allocations);
    }
}

static unsigned stream_fault_mode;
static void http_stream_allocations(void)
{
    VM vm = {0};
    Value *args[] = {
        value_data(V_STR, (const uint8_t *)"127.0.0.1", 9),
        value_size(1), value_bool(false), value_data(V_BYTES, NULL, 0),
        value_size(64), value_size(1),
    };
    bool valid = true;
    for (size_t i = 0; i < 6; i++) if (!args[i]) valid = false;
    if (valid) {
        Value *duration = value_big(V_DURATION, &args[5]->as.integer);
        if (duration) {
            release(args[5]); args[5] = duration;
            Value *opened = http_stream_open_typed(&vm, args);
            if (opened && !strcmp(opened->as.named.name, "Ok")) {
                Value *handle = opened->as.named.values[0], *error = NULL;
                if (stream_fault_mode == 0) {
                    release(http_stream_close_typed(&vm, handle));
                } else {
                    VMHttpStreamRead *read = http_stream_read_start(&vm, handle, &error);
                    release(error);
                    if (read) {
                        if (stream_fault_mode == 1) http_stream_read_cancel(read);
                        else {
                            if (stream_fault_mode == 2) http_stream_destroy(&vm);
                            while (!http_stream_read_poll(read, 1)) { }
                            release(http_stream_read_finish(read));
                        }
                    }
                }
            }
            http_stream_destroy(&vm);
            release(opened); // Handle may outlive its VM table.
        }
    }
    http_stream_destroy(&vm);
    for (size_t i = 0; i < 6; i++) release(args[i]);
}

static void http_allocations(void)
{
    static const uint8_t request[] = "GET / HTTP/1.1\r\nHost: test\r\n\r\n";
    Value *args[] = {
        value_data(V_STR, (const uint8_t *)"127.0.0.1", 9),
        value_size(1), value_bool(false),
        value_data(V_BYTES, request, sizeof(request) - 1),
        value_size(64), value_size(10),
    };
    bool valid = true;
    for (size_t i = 0; i < 6; i++) if (!args[i]) valid = false;
    if (valid) {
        VMHttpTransport *transport = http_transport_start(args);
        if (transport) {
            for (size_t i = 0; i < 100 && !http_transport_poll(transport, 1); i++) {}
            http_transport_destroy(transport);
        }
    }
    for (size_t i = 0; i < 6; i++) release(args[i]);
}

/* Sweep through real admission, handler activation and final report ownership. */
static size_t server_port;
static int server_peer;
static size_t server_cancel;
static const char *server_syscall;
static bool server_streaming;

static void server_allocations(void)
{
    char *params[] = {"request"};
    Instruction code[] = {{.op = OP_LOAD, .name = "request"},
                          {.op = OP_MAKE_VARIANT, .name = "Result", .name2 = "Ok", .count = 1},
                          {.op = OP_RETURN}};
    char *stream_params[] = {"max_bytes"};
    Instruction stream_code[] = {{.op = OP_LOAD, .name = "max_bytes"},
                                 {.op = OP_AWAIT_CALL,
                                  .name = "$tcp_server_read_chunk",
                                  .arity = 1},
                                 {.op = OP_RETURN}};
    Function fn = {.name = "reply",
                   .is_async = true,
                   .param_count = 1,
                   .params = server_streaming ? stream_params : params,
                   .ins = server_streaming ? stream_code : code,
                   .ins_count = 3};
    Program program = {.functions = &fn, .count = 1};
    VM vm = {.program = &program};
    Value *address = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    if (!address) {
        return;
    }
    struct sockaddr_in peer_address = {.sin_family = AF_INET,
                                       .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
    int reservation = socket(AF_INET, SOCK_STREAM, 0);
    if (reservation < 0) {
        release(address);
        return;
    }
    assert(!bind(reservation, (struct sockaddr *)&peer_address, sizeof(peer_address)));
    socklen_t length = sizeof(peer_address);
    assert(!getsockname(reservation, (struct sockaddr *)&peer_address, &length));
    server_port = ntohs(peer_address.sin_port);
    close(reservation);
    if (server_syscall) {
        fault_syscall(server_syscall, 1, EIO);
    }
    VMTcpServerLimits limits = {1, 1, 64, 64, 100, 100, 100};
    Value *context = server_streaming ? value_size(16) : NULL;
    if (server_streaming && !context) {
        release(address);
        return;
    }
    VMTcpServer *server = server_streaming
                              ? tcp_server_start_stream(&vm, (VMCallable){&fn, NULL}, context, address, server_port,
                                                        limits, false)
                              : tcp_server_start(&vm, (VMCallable){&fn, NULL}, address, server_port, limits, false);
    release(context);
    release(address);
    if (server && !tcp_server_done(server)) {
        server_peer = socket(AF_INET, SOCK_STREAM, 0);
        assert(server_peer >= 0);
        assert(!connect(server_peer, (struct sockaddr *)&peer_address, sizeof(peer_address)));
        /* use write, leaving injected send for the server response */
        assert(write(server_peer, "x", 1) == 1);
        if (!server_streaming) {
            assert(!shutdown(server_peer, SHUT_WR));
        }
        for (size_t i = 0; i < 500 && !tcp_server_done(server); i++) {
            tcp_server_poll(server, 1);
            if (server_cancel == 1) {
                break; /* pending input */
            }
            tcp_server_advance(server, server_cancel == 2 ? 1 : 64);
            if (server_cancel == 2) {
                break; /* handler frames */
            }
        }
        if (!server_cancel) {
            assert(tcp_server_done(server));
        }
        close(server_peer);
    }
    tcp_server_destroy(server);
    assert(fault_descriptors() == 0);
}

static void coverage_allocations(void)
{
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = 5}}, {.op = OP_RETURN}};
    Function fn = {.name = "main", .ins = code, .ins_count = 2};
    Program program = {.count = 1, .functions = &fn};
    VMCoverage *coverage = vm_coverage_create(&program, 2, UINT64_MAX);
    if (coverage) {
        VM vm = {.program = &program, .coverage = coverage};
        Value *result = execute(&vm, &fn, NULL);
        if (result) assert(!vm.error);
        else assert(vm.error);
        release(result);
        vm_coverage_destroy(coverage);
    }
}

static void coverage_remove_files(const char *directory)
{
    DIR *dir = opendir(directory);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir))) {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) continue;
        char path[1024];
        snprintf(path, sizeof(path), "%s/%s", directory, entry->d_name);
        assert(!unlink(path));
    }
    assert(!closedir(dir) && !rmdir(directory));
}
static void coverage_session_allocations(void)
{
    char directory[] = "/tmp/panack-session-fault-XXXXXX";
    assert(mkdtemp(directory));
    char artifact[512], inventory[512], session[512];
    snprintf(artifact, sizeof(artifact), "%s/artifact", directory);
    snprintf(inventory, sizeof(inventory), "%s/inventory", directory);
    snprintf(session, sizeof(session), "%s/session", directory);
    FILE *file = fopen(artifact, "wb");
    assert(file && fwrite("artifact", 1, 8, file) == 8 && !fclose(file));
    file = fopen(inventory, "wb");
    assert(file && fwrite("inventory", 1, 9, file) == 9 && !fclose(file));
    const char *artifacts[] = {artifact}, *inventories[] = {inventory};
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = 5}}, {.op = OP_RETURN}};
    Function function = {.name = "main", .ins = code, .ins_count = 2};
    Program program = {.count = 1, .functions = &function};
    VMCoverageRun *root = vm_coverage_session_create(session, 1, artifacts, inventories, &program);
    if (root) {
        VMCoverageRun *child = vm_coverage_child(root, &program, (const uint8_t *)"artifact", 8, "nested\n");
        if (child) {
            VM vm = {.program = &program, .coverage_run = child, .coverage = vm_coverage_run_collector(child)};
            release(execute(&vm, &function, NULL));
            vm_coverage_run_close(child);
        }
        char *ticket = vm_coverage_process_ticket(root);
        if (ticket) {
            VMCoverageRun *process = vm_coverage_session_inherit(ticket, (const uint8_t *)"artifact", 8, &program);
            vm_coverage_run_close(process);
            free(ticket);
        }
        vm_coverage_run_close(root);
    }
    coverage_remove_files(session);
    coverage_remove_files(directory);
}

void root_read_faults(void);
void console_write_faults(void);
void console_read_faults(void);
void process_async_faults(void);

static Value *state_fixture, *state_cell_fixture;

static Value *function_reference_fixture;

static void function_reference_allocations(void)
{
    Function function = {.name = "target"};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    Value *result = builtin_call(&vm, "$intrinsic_function", &function_reference_fixture);
    if (fault_triggered()) assert(!result && vm.error);
    else assert(result && result->kind == V_CLOSURE && result->as.named.count == 0);
    release(result);
    assert(function_reference_fixture->refs == 1);
}

static size_t state_execution_mode;

static void state_execution_allocations(void)
{
    char *params[] = {"value"};
    Instruction identity[] = {{.op = OP_LOAD, .name = "value"}, {.op = OP_RETURN}};
    Instruction update[] = {{.op = OP_LOAD, .name = "value"},
        {.op = OP_CONST, .constant = {.tag = 3, .text = "identity", .text_length = 8}},
        {.op = OP_CALL, .name = "state_update", .arity = 2}, {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "identity", .params = params, .param_count = 1, .pure = true,
         .ins = identity, .ins_count = 2},
        {.name = "update", .params = params, .param_count = 1, .ins = update, .ins_count = 4}};
    Program program = {.functions = functions, .count = 2};
    VM vm = {.program = &program};
    StateReservation held = {0};
    if (state_execution_mode >= 2) assert(state_reserve(state_cell_fixture, &held) == STATE_OK);
    const char *error = NULL;
    VMExecution *run = vm_execution_create(&vm, &functions[1], &state_cell_fixture, NULL, NULL, &error);
    if (run) {
        VMExecutionStatus result = vm_execution_advance(run, state_execution_mode == 0 ? 6 : 3);
        if (fault_triggered()) assert(result == VM_TRAPPED && vm.error);
        else assert(result == (state_execution_mode >= 2 ? VM_WAITING :
                               state_execution_mode == 0 ? VM_COMPLETED : VM_YIELDED));
        if (!fault_triggered() && state_execution_mode == 3) {
            state_abort(&held);
            assert(vm_execution_poll_network(run, 0));
            result = vm_execution_advance(run, 3);
            if (fault_triggered()) assert(result == VM_TRAPPED && vm.error);
            else assert(result == VM_COMPLETED);
        }
        assert(vm_execution_destroy(run));
    } else assert(fault_triggered() && error);
    state_abort(&held);
    assert(state_cell_fixture->refs == 1 && !state_cell_fixture->as.state.reservation);
}

static void state_creation_allocations(void)
{
    size_t refs = state_fixture->refs;
    StateStatus status;
    Value *cell = state_create(state_fixture, &status);
    if (fault_triggered()) assert(!cell && status == STATE_OUT_OF_MEMORY);
    else assert(cell && status == STATE_OK);
    release(cell);
    assert(state_fixture->refs == refs);
}

static void state_commit_allocations(void)
{
    StateReservation reservation = {0};
    assert(state_reserve(state_cell_fixture, &reservation) == STATE_OK);
    StateStatus status = state_commit(&reservation, state_fixture);
    if (fault_triggered()) {
        assert(status == STATE_OUT_OF_MEMORY && reservation.cell == state_cell_fixture);
        Value *snapshot = state_reserved_read(&reservation);
        assert(snapshot->kind == V_UNIT);
        release(snapshot);
        state_abort(&reservation);
    } else {
        assert(status == STATE_OK && !reservation.cell);
    }
    /* Restore the fixture directly without adding allocation sites to the
     * sweep. Production rollback uses state_abort, as checked above. */
    release(state_cell_fixture->as.state.payload);
    state_cell_fixture->as.state.payload = value_unit();
    assert(state_fixture->refs == 1 && state_cell_fixture->refs == 1);
}

static void effect_inference_allocations(void)
{
    Instruction caller[] = {{.op = OP_CALL, .name = "worker"}, {.op = OP_RETURN}};
    Instruction worker[] = {{.op = OP_CALL, .name = "http_writer_get_status", .arity = 1}, {.op = OP_RETURN}};
    Function functions[] = {{.name = "main", .is_async = true, .ins = caller, .ins_count = 2},
        {.name = "worker", .ins = worker, .ins_count = 2}};
    Program program = {.functions = functions, .count = 2};
    const char *error = NULL;
    bool ok = verify(&program, &error);
    assert(ok == !fault_triggered());
    if (ok) assert(functions[1].local_effect && program.resolved_calls);
    else assert(error && !strcmp(error, "native VM out of memory") &&
                !program.verified_function_order && !program.resolved_calls);
}

static Value *depth_fixture, *depth_peer, *depth_map, *depth_set;
static unsigned equality_mode;

static void deep_equality_allocations(void)
{
    if (equality_mode == 0) {
        ValueEquality result = value_equal(depth_fixture, depth_peer);
        assert(result == (fault_triggered() ? VALUE_EQUALITY_ERROR : VALUE_EQUAL));
    } else {
        const char *error = NULL;
        Value *result;
        if (equality_mode <= 2) {
            result = binary_value(equality_mode == 1 ? 5 : 6, depth_fixture, depth_peer, &error);
            if (result) assert(result->kind == V_BOOL && result->as.boolean == (equality_mode == 1));
        } else {
            const char *names[] = {"map_get", "map_has", "map_put", "set_has", "set_add"};
            Value *arguments[] = {equality_mode < 6 ? depth_map : depth_set, depth_peer, value_bool(true)};
            VM vm = {0};
            result = builtin_call(&vm, names[equality_mode - 3], arguments);
            error = vm.error;
            if (result && (equality_mode == 3 || equality_mode == 4 || equality_mode == 6))
                assert(result->kind == V_BOOL && result->as.boolean);
        }
        assert((result != NULL) == !fault_triggered());
        assert(!error);
        release(result);
    }
    assert(depth_fixture->refs == 3 && depth_peer->refs == 1);
}


static void deep_render_allocations(void)
{
    Buffer text = {0};
    bool ok = render(&text, depth_fixture, false);
    assert(ok == !fault_triggered());
    if (ok) assert(text.length == 2 * 256 + 4);
    free(text.data);
    assert(depth_fixture->refs == 1);
}

static void equality_growth_boundaries(void)
{
    const size_t depths[] = {31, 32, 33, 64, 65};
    const size_t mismatch_levels[] = {0, 31, 32, 33, 64};
    for (size_t d = 0; d < sizeof(depths) / sizeof(*depths); d++) {
        size_t depth = depths[d];
        Value a[65] = {0}, b[65] = {0};
        Value *left[65], *right[65];
        Value yes = {.kind = V_BOOL, .as.boolean = true};
        Value peer = {.kind = V_BOOL, .as.boolean = true};
        for (size_t i = 0; i < depth; i++) {
            left[i] = i ? &a[i - 1] : &yes;
            right[i] = i ? &b[i - 1] : &peer;
            a[i] = (Value){.kind = V_ARRAY, .as.sequence = {.count = 1, .items = &left[i]}};
            b[i] = (Value){.kind = V_ARRAY, .as.sequence = {.count = 1, .items = &right[i]}};
        }
        /* Equal and deepest-leaf unequal walks use the same growth schedule.
         * Header mismatches do not push their own frame or allocate for it. */
        for (size_t mode = 0; mode < 7; mode++) {
            size_t frames = depth, changed = SIZE_MAX;
            if (mode >= 2) {
                size_t level = mismatch_levels[mode - 2];
                if (level >= depth) {
                    continue;
                }
                frames = level;
                changed = depth - 1 - level;
                b[changed].kind = V_SET;
            }
            peer.as.boolean = mode != 1;
            size_t allocations = frames > 64 ? 2 : frames > 32 ? 1 : 0;
            for (size_t failure = 0; failure <= allocations + 1; failure++) {
                size_t live = fault_live();
                fault_reset(failure);
                ValueEquality result = value_equal(&a[depth - 1], &b[depth - 1]);
                bool failed = failure && failure <= allocations;
                assert(result == (failed ? VALUE_EQUALITY_ERROR
                                  : mode ? VALUE_UNEQUAL
                                         : VALUE_EQUAL));
                assert(fault_attempts() == (failed ? failure : allocations));
                assert(fault_triggered() == failed && fault_live() == live);
            }
            if (changed != SIZE_MAX) {
                b[changed].kind = V_ARRAY;
            }
        }
        fault_reset(1);
        assert(value_equal(&a[depth - 1], &a[depth - 1]) == VALUE_EQUAL);
        assert(!fault_attempts() && !fault_triggered());
    }
    fault_reset(0);
}

static void depth_allocation_contracts(void)
{
    equality_growth_boundaries();
    fault_reset(0);
    depth_fixture = value_bool(true);
    for (size_t i = 0; i < 256; i++) {
        Value *next = value_sequence(V_ARRAY, &depth_fixture, 1);
        assert(next);
        release(depth_fixture);
        depth_fixture = next;
    }
    sweep("deep rendering worklist growth", deep_render_allocations);
    depth_peer = value_bool(true);
    for (size_t i = 0; i < 256; i++) {
        Value *next = value_sequence(V_ARRAY, &depth_peer, 1);
        assert(next);
        release(depth_peer);
        depth_peer = next;
    }
    Value *binding[] = {depth_fixture, value_bool(true)};
    depth_map = value_sequence(V_MAP, binding, 2);
    depth_set = value_sequence(V_SET, &depth_fixture, 1);
    assert(depth_map && depth_set);
    for (equality_mode = 0; equality_mode < 8; equality_mode++)
        sweep("deep equality and collection allocation failures", deep_equality_allocations);
    release(depth_map);
    release(depth_set);
    release(depth_peer);
    /* The last-owner drain must not allocate, even with failure armed. */
    fault_reset(1);
    release(depth_fixture);
    assert(!fault_triggered() && fault_attempts() == 0 && fault_live() == 0);
    fault_reset(0);
}


static void endpoint_allocations(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    if (!budget) { assert(fault_triggered()); return; }
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t argument = 0;
    VMSchemaInput input = {.types = types, .type_count = 2, .arguments = &argument, .argument_count = 1};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
    VMSchemaHandle *type = NULL;
    Value *endpoint = NULL;
    if (owner) {
        status = vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &type);
        if (status == SCHEMA_OK) status = vm_schema_endpoint_create(type, 1, 1, 0, &endpoint);
        if (status != SCHEMA_OK) assert(status == SCHEMA_NO_MEMORY && fault_triggered());
    } else assert(status == SCHEMA_NO_MEMORY && fault_triggered());
    vm_schema_handle_release(type); vm_schema_owner_release(owner); release(endpoint);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void worker_source_allocations(void)
{
    char *params[] = {"endpoint"};
    Instruction code[] = {{.op = OP_LOAD, .name = "endpoint"},
                          {.op = OP_AWAIT_CALL, .name = "worker_receive_async", .arity = 1},
                          {.op = OP_RETURN}};
    Function function = {.name = "receive",
                         .is_async = true,
                         .params = params,
                         .param_count = 1,
                         .ins = code,
                         .ins_count = 3};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program};
    const char *error;
    VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
    if (!group) {
        assert(fault_triggered());
        return;
    }
    VMWorkerQueueLimits limits = {1, 1, 1, 16};
    VMWorkerService *service = vm_worker_service_create(&group, 1, 1, &limits, 1);
    if (!service) {
        assert(fault_triggered());
        vm_worker_group_destroy(group);
        return;
    }
    uint8_t grants[] = {VM_SERVICE_RECEIVE};
    VMServiceInvocation token;
    assert(vm_worker_service_prepare(service, 0, grants, 1, &token));
    Value *endpoint = vm_worker_service_endpoint(service, token, 0);
    if (endpoint) {
        VMTaskId task = vm_worker_group_add(group, &function, &endpoint, UINT64_MAX, &error);
        if (task.slot) {
            assert(vm_worker_service_bind(service, token, task));
            assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
            assert(vm_worker_group_pump(group, 0, 10));
            vm_worker_service_source_poll(service);
            assert(vm_worker_service_close(service, 0));
            vm_worker_service_source_poll(service);
            assert(vm_worker_group_pump(group, 0, 10));
        } else {
            assert(fault_triggered());
        }
    } else {
        assert(fault_triggered());
    }
    vm_worker_group_stop(group);
    vm_worker_service_end(service, token);
    vm_worker_service_source_poll(service);
    VMServiceOutcome outcome;
    while (vm_worker_service_next(service, &outcome)) {
        if (outcome.receive && outcome.message.id) {
            assert(vm_worker_service_release(service, outcome.queue, outcome.message));
        }
    }
    assert(vm_worker_service_destroy(service));
    vm_worker_group_destroy(group);
    release(endpoint);
}

static void worker_snapshot_service_allocations(void)
{
    size_t sites = 0;
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        VMSchemaType type = {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
        VMSchemaInput input = {.types = &type, .type_count = 1};
        VMSchemaStatus status;
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
        VMSchemaHandle *handle = NULL;
        assert(owner && vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
        char *params[] = {"value"};
        Instruction code[] = {{.op = OP_LOAD, .name = "value"},
            {.op = OP_CALL, .name = "print", .arity = 1}, {.op = OP_RETURN}};
        Function function = {.name = "send", .params = params, .param_count = 1, .ins = code, .ins_count = 3};
        Program program = {.functions = &function, .count = 1};
        VM vm = {.program = &program};
        const char *error;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        Value *value = value_data(V_STR, (const uint8_t *)"payload", 7);
        VMTaskId task = vm_worker_group_add(group, &function, &value, UINT64_MAX, &error);
        assert(task.slot && vm_worker_group_expect_completion(group, task));
        assert(vm_worker_group_start(group) && vm_worker_group_pump(group, 0, 100));
        VMOperationId operation;
        Value *borrowed;
        assert(vm_worker_group_pending(group, task, &operation, &borrowed));
        size_t refs = value->refs;
        VMWorkerQueueLimits limits[] = {{1, 1, 1, 4096}, {1, 1, 1, 4}};
        VMWorkerQueueSchema schemas[] = {{handle, 16, 128}, {0}};
        fault_reset(failure);
        VMWorkerService *service = vm_worker_service_create_configured(&group, 1, 1, limits, schemas, 2);
        if (service) {
            assert(vm_worker_service_send_value(service, 0, 0, operation, value));
            assert(value->refs == refs);
        } else assert(fault_triggered());
        if (!failure) sites = fault_attempts();
        else { assert(fault_triggered()); sweeps++; }
        fault_reset(0);
        vm_worker_group_stop(group);
        if (service) {
            vm_worker_service_poll(service);
            VMServiceOutcome outcome;
            assert(vm_worker_service_next(service, &outcome));
            assert(outcome.status == QUEUE_COMMITTED || outcome.status == QUEUE_NO_MEMORY);
            if (outcome.status == QUEUE_NO_MEMORY)
                assert(!vm_worker_service_usage(service, 0).bytes && !vm_worker_service_usage(service, 0).messages);
            assert(vm_worker_service_abort(service, 0));
            VMQueueTicket discarded;
            while (vm_worker_service_discarded(service, 0, &discarded))
                assert(vm_worker_service_release(service, 0, discarded));
            assert(vm_worker_service_destroy(service));
        }
        vm_worker_group_destroy(group); release(value);
        vm_schema_handle_release(handle); vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
        assert(!fault_live());
    }
    printf("typed service allocation failures: %zu checked\n", sites);
}

static void worker_source_send_allocations(void)
{
    size_t sites = 0;
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        char *params[] = {"endpoint", "data"};
        Instruction code[] = {{.op = OP_LOAD, .name = "endpoint"},
                              {.op = OP_LOAD, .name = "data"},
                              {.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2},
                              {.op = OP_RETURN}};
        Function function = {.name = "send",
                             .is_async = true,
                             .params = params,
                             .param_count = 2,
                             .ins = code,
                             .ins_count = 4};
        Program program = {.functions = &function, .count = 1};
        VM vm = {.program = &program};
        const char *error;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        VMWorkerQueueLimits limits = {1, 1, 1, 16};
        VMWorkerService *service = vm_worker_service_create(&group, 1, 1, &limits, 1);
        uint8_t grants[] = {VM_SERVICE_SEND};
        VMServiceInvocation token;
        assert(service && vm_worker_service_prepare(service, 0, grants, 1, &token));
        Value *endpoint = vm_worker_service_endpoint(service, token, 0);
        Value *bytes = value_data(V_BYTES, (const uint8_t *)"abc", 3);
        Value *arguments[] = {endpoint, bytes};
        VMTaskId task = vm_worker_group_add(group, &function, arguments, UINT64_MAX, &error);
        assert(task.slot && vm_worker_service_bind(service, token, task));
        release(endpoint);
        release(bytes);
        assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
        assert(vm_worker_group_pump(group, 0, 100));
        /* Sweep payload copy, typed result allocation and completion delivery. */
        fault_reset(failure);
        vm_worker_service_source_poll(service);
        assert(vm_worker_group_pump(group, 0, 100));
        if (!failure) {
            sites = fault_attempts();
            assert(sites && vm_worker_group_status(group, task) == TASK_COMPLETED);
        } else {
            assert(fault_triggered() && vm_worker_group_status(group, task) == TASK_TRAPPED);
        }
        fault_reset(0);
        VMServiceOutcome outcome;
        assert(vm_worker_service_next(service, &outcome));
        if (failure == 1) {
            assert(outcome.status == QUEUE_NO_MEMORY);
            assert(vm_worker_service_usage(service, 0).messages == 0);
        } else {
            assert(outcome.status == QUEUE_COMMITTED);
        }
        assert(!vm_worker_service_next(service, &outcome));
        vm_worker_group_stop(group);
        vm_worker_service_source_poll(service);
        assert(vm_worker_service_abort(service, 0));
        VMQueueTicket discarded;
        while (vm_worker_service_discarded(service, 0, &discarded)) {
            assert(vm_worker_service_release(service, 0, discarded));
        }
        assert(vm_worker_service_destroy(service));
        vm_worker_group_destroy(group);
        assert(fault_live() == 0);
    }
}

static uint8_t *typed_artifact;
static size_t typed_artifact_length;
static bool typed_native_artifact, typed_async_artifact, typed_tcp_artifact, typed_scoped_artifact;
static void typed_execution_allocations(void)
{
    Program program = {0}; const char *error = NULL;
    if (decode(typed_artifact, typed_artifact_length, &program, &error) && verify(&program, &error)) {
        VM vm = {.program = &program};
        Value *args[4] = {0};
        if (typed_native_artifact) {
            const uint8_t bad_path[] = {'/', 255};
            args[0] = value_data(V_PATH, (const uint8_t *)"/tmp/file", 9);
            args[1] = value_data(V_PATH, bad_path, sizeof(bad_path));
            args[2] = value_data(V_PATH, (const uint8_t *)"child", 5);
            args[3] = value_size(1);
            if (args[3]) args[3]->kind = V_DURATION;
            if (!args[0] || !args[1] || !args[2] || !args[3]) {
                assert(fault_triggered());
                for (size_t i = 0; i < 4; i++) release(args[i]);
                free_program(&program); return;
            }
        }
        Value *result = NULL;
        if (typed_async_artifact || typed_tcp_artifact) {
            VMExecution *execution = vm_execution_create_async(&vm, program_function(&program, "entry"),
                                                               NULL, NULL, NULL, &error);
            if (execution) {
                if (typed_tcp_artifact) { assert(vm_execution_enable_tcp(execution)); assert(vm_execution_enable_server(execution)); }
                VMExecutionStatus state; size_t turns = 0;
                do {
                    state = vm_execution_advance(execution, 1); assert(++turns < 20000);
                    if (state == VM_WAITING && typed_tcp_artifact) {
                        vm_execution_poll_network(execution, 0);
                        vm_execution_pump_server(execution, 1, 0);
                        state = vm_execution_advance(execution, 1);
                    }
                } while (state == VM_YIELDED || (typed_tcp_artifact && state == VM_WAITING));
                if (state == VM_COMPLETED) result = retain(vm_execution_result(execution));
                assert(vm_execution_destroy(execution));
            } else vm.error = error;
        } else result = execute(&vm, program_function(&program, typed_native_artifact ? "exercise" : "main"),
                                typed_native_artifact ? args : NULL);
        for (size_t i = 0; i < 4; i++) release(args[i]);
        if (result) {
            assert(typed_scoped_artifact ? result->kind == V_UNIT : result->kind == V_RECORD && value_schema(result));
            free_program(&program); /* Escaped typed values retain schemas. */
            release(result);
        } else {
            assert(fault_triggered() && vm.error && strstr(vm.error, "out of memory"));
        }
    } else assert(fault_triggered() && error);
    free_program(&program);
}

static void typed_collection_cancellation(void)
{
    fault_reset(0);
    size_t original = fault_live();
    Program program = {0}; const char *error = NULL;
    assert(decode(typed_artifact, typed_artifact_length, &program, &error) && verify(&program, &error));
    VM vm = {.program = &program}; Function *entry = program_function(&program, "main");
    size_t baseline = fault_live(), steps = 0;
    VMExecution *execution = vm_execution_create(&vm, entry, NULL, NULL, NULL, &error);
    assert(execution && !error);
    VMExecutionStatus state;
    do {
        state = vm_execution_advance(execution, 1);
        assert(++steps <= 1024);
    } while (state == VM_YIELDED);
    assert(state == VM_COMPLETED && !vm.error);
    Value *result = vm_execution_result(execution); size_t answer = 0;
    assert(result && result->kind == V_RECORD && value_schema(result) && result->as.named.count == 1 &&
        result->as.named.values[0]->kind == V_NAT && value_index(result->as.named.values[0], &answer) && answer == 1);
    assert(vm_execution_destroy(execution) && !vm.execution && fault_live() == baseline);
    for (size_t stop = 0; stop < steps; stop++) {
        execution = vm_execution_create(&vm, entry, NULL, NULL, NULL, &error);
        assert(execution && !error && vm_execution_advance(execution, stop) == VM_YIELDED);
        assert(!vm.error && vm_execution_destroy(execution) && !vm.execution);
        assert(fault_live() == baseline);
    }
    free_program(&program); assert(fault_live() == original);
    printf("typed collection callback cancellation: %zu exact allocation baselines passed\n", steps);
}

static void typed_worker_allocations(bool generic)
{
    size_t sites = 0, baseline = fault_live();
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        Program program = {0}; const char *error = NULL;
        assert(decode(typed_artifact, typed_artifact_length, &program, &error) && verify(&program, &error));
        VM vm = {.program = &program};
        Value *root = execute(&vm, program_function(&program, "main"), NULL);
        assert(root && value_schema(root));
        VMWorkerQueue *queue = vm_worker_queue_create_typed(1, 1, 1, 1048576, value_schema(root), 256, 65536);
        VMQueueTicket send, receive, lease;
        assert(vm_worker_queue_send_value(queue, root, &send) == QUEUE_COMMITTED);
        assert(vm_worker_queue_receive(queue, &receive) == QUEUE_RECEIVED);
        assert(vm_worker_queue_receive_status(queue, receive, &lease) == QUEUE_RECEIVED);
        Value *copy = NULL; assert(vm_worker_queue_value(queue, lease, &copy));
        size_t refs = copy->refs, bytes = vm_worker_queue_usage(queue).bytes;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error); assert(group);
        size_t live = fault_live();
        fault_reset(failure);
        VMSchemaHandle *types[] = {value_schema(root)};
        Function *handler = program_function(&program, generic ? "snapshot_forward" : "handler");
        VMTaskId task = vm_worker_group_add_received_typed(group, queue, lease,
            handler, generic ? types : NULL, generic ? 1 : 0, UINT64_MAX, &error);
        if (!failure) { sites = fault_attempts(); assert(task.slot == 1 && !error); }
        else {
            assert(fault_triggered() && !task.slot && error);
            assert(copy->refs == refs && vm_worker_queue_usage(queue).bytes == bytes);
            assert(fault_live() == live);
        }
        fault_reset(0);
        if (!task.slot) task = vm_worker_group_add_received_typed(group, queue, lease,
            handler, generic ? types : NULL, generic ? 1 : 0, UINT64_MAX, &error);
        assert(task.slot == 1 && !error);
        assert(vm_worker_group_expect_completion(group, task));
        vm_worker_queue_destroy(queue); release(root);
        assert(vm_worker_group_start(group));
        for (size_t i = 0; i < 100 && !vm_worker_group_done(group); i++)
            assert(vm_worker_group_pump(group, 0, 100));
        assert(vm_worker_group_status(group, task) == TASK_COMPLETED);
        vm_worker_group_destroy(group); free_program(&program);
        assert(fault_live() == baseline);
    }
    printf("typed handler allocation failures: %zu checked\n", sites);
}

static void typed_async_allocations(bool explicit_result)
{
    size_t sites = 0, baseline = fault_live();
    for (size_t failure = 0; failure <= sites; failure++) {
        fault_reset(0);
        TypedWorkerFixture f; assert(typed_worker_fixture_init(&f));
        if (explicit_result) {
            f.receive_code[1].op = OP_TYPED_NATIVE_AWAIT; f.receive_code[1].target = 6;
            f.send_code[2].op = OP_TYPED_NATIVE_AWAIT; f.send_code[2].target = 7;
            const char *verification_error = NULL;
            assert(verify(&f.program, &verification_error));
        }
        VM vm = {.program = &f.program}; const char *error = NULL;
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error); assert(group);
        VMWorkerQueueLimits limits = {1, 1, 1, 4096};
        VMWorkerQueueSchema schema = {f.payload, 16, 128};
        VMWorkerService *service = vm_worker_service_create_configured(&group, 1, 2, &limits, &schema, 1);
        assert(service);
        uint8_t grants[] = {VM_SERVICE_SEND | VM_SERVICE_RECEIVE};
        VMServiceInvocation token[2]; Value *endpoint[2]; VMTaskId task[2];
        Value *text = value_data(V_STR, (const uint8_t *)"typed", 5);
        Value *data = value_sequence(V_ARRAY, &text, 1); assert(text && data);
        for (size_t n = 0; n < 2; n++) {
            assert(vm_worker_service_prepare(service, 0, grants, 1, &token[n]));
            endpoint[n] = vm_worker_service_endpoint_typed(service, token[n], 0, f.endpoint);
            Value *args[] = {endpoint[n], data};
            task[n] = vm_worker_group_add(group, &f.functions[n ? 1 : 2], args, UINT64_MAX, &error);
            assert(task[n].slot && vm_worker_service_bind(service, token[n], task[n]));
            assert(vm_worker_group_expect_completion(group, task[n]));
            release(endpoint[n]);
        }
        release(data); release(text);
        assert(vm_worker_group_start(group));
        fault_reset(failure);
        for (size_t turn = 0; turn < 6; turn++) {
            assert(vm_worker_group_pump(group, 0, 100));
            vm_worker_service_source_poll(service);
        }
        if (!failure) { sites = fault_attempts(); assert(vm_worker_group_done(group) && !vm_worker_group_failed(group)); }
        else assert(fault_triggered());
        fault_reset(0);
        vm_worker_group_stop(group); vm_worker_service_source_poll(service);
        VMServiceOutcome outcome;
        while (vm_worker_service_next(service, &outcome)) {
            if (outcome.receive && outcome.message.id)
                assert(vm_worker_service_release(service, 0, outcome.message));
        }
        assert(vm_worker_service_abort(service, 0));
        VMQueueTicket discarded;
        while (vm_worker_service_discarded(service, 0, &discarded))
            assert(vm_worker_service_release(service, 0, discarded));
        assert(vm_worker_service_destroy(service));
        vm_worker_group_destroy(group); typed_worker_fixture_destroy(&f);
        assert(fault_live() == baseline);
    }
    printf("typed async %s admission/completion failures: %zu checked\n",
           explicit_result ? "explicit-result" : "legacy", sites);
}

static void typed_callable_allocations(void)
{
    TypedCallableFixture fixture;
    if (!typed_callable_fixture_init(&fixture)) {
        assert(fault_triggered()); typed_callable_fixture_destroy(&fixture); return;
    }
    VM vm = {.program = &fixture.program};
    Value *function = NULL, *widened = NULL, *async = NULL, *number = NULL;
    VMExecution *execution = NULL;
    const char *error = NULL;
    function = execute(&vm, &fixture.functions[1], NULL);
    if (!function) { assert(fault_triggered() && vm.error); goto done; }
    if (vm_schema_convert(fixture.pure, fixture.ordinary, function, &widened) != SCHEMA_OK) {
        assert(fault_triggered() && !widened); goto done;
    }
    if (vm_schema_callable_create(fixture.async, 0, "async_fn", &async) != SCHEMA_OK) {
        assert(fault_triggered() && !async); goto done;
    }
    number = value_size(7);
    if (!number) { assert(fault_triggered()); goto done; }
    Value *args[] = {async, number};
    execution = vm_execution_create_async(&vm, &fixture.functions[4], args, NULL, NULL, &error);
    if (!execution) { assert(fault_triggered() && error); goto done; }
    VMExecutionStatus state;
    do { state = vm_execution_advance(execution, 1); } while (state == VM_YIELDED);
    if (state != VM_COMPLETED) assert(fault_triggered() && state == VM_TRAPPED && vm.error);
    else assert(vm_execution_result(execution)->kind == V_NAT);
 done:
    if (execution) assert(vm_execution_destroy(execution));
    release(number); release(async); release(widened);
    typed_callable_fixture_destroy(&fixture);
    release(function); /* Escaped callable release after owner/program teardown. */
}

static void typed_closure_allocations(void)
{
    TypedClosureFixture fixture;
    if (!typed_closure_fixture_init(&fixture)) {
        assert(fault_triggered()); typed_closure_fixture_destroy(&fixture); return;
    }
    VM vm = {.program = &fixture.program}; const char *error = NULL;
    Value *captured = value_size(7), *argument = value_size(99), *closure = NULL, *widened = NULL, *result = NULL;
    VMExecution *execution = NULL;
    if (!captured || !argument) { assert(fault_triggered()); goto done; }
    execution = vm_execution_create_typed_pending(&vm, &fixture.functions[2], &captured,
                                                   &fixture.nat, 1, NULL, NULL, &error);
    if (!execution) { assert(fault_triggered() && error); goto done; }
    VMExecutionStatus state;
    do { state = vm_execution_advance(execution, 1); } while (state == VM_YIELDED);
    if (state != VM_COMPLETED) { assert(fault_triggered() && vm.error); goto done; }
    closure = retain(vm_execution_result(execution));
    assert(vm_execution_destroy(execution)); execution = NULL;
    if (vm_schema_convert(fixture.pure, fixture.ordinary, closure, &widened) != SCHEMA_OK) {
        assert(fault_triggered() && !widened); goto done;
    }
    Value *args[] = {closure, argument};
    result = execute(&vm, &fixture.functions[3], args);
    if (!result) assert(fault_triggered() && vm.error);
    else assert(value_equal(result, captured) == VALUE_EQUAL);
 done:
    if (execution) assert(vm_execution_destroy(execution));
    release(result); release(argument); release(widened); release(captured);
    typed_closure_fixture_destroy(&fixture);
    release(closure);
}

static void typed_state_allocations(void)
{
    TypedStateFixture f;
    if (!typed_state_fixture_init(&f)) {
        assert(fault_triggered()); typed_state_fixture_destroy(&f); return;
    }
    VM vm = {.program = &f.program}; const char *error = NULL;
    Value *cell = execute(&vm, &f.functions[0], NULL), *callback = NULL, *read = NULL;
    VMExecution *e = NULL; StateReservation held = {0};
    if (!cell) { assert(fault_triggered() && vm.error); goto done; }
    if (vm_schema_callable_create(f.pure, 2, "transform", &callback) != SCHEMA_OK) {
        assert(fault_triggered()); goto done;
    }
    Value *args[] = {cell, callback};
    assert(state_reserve(cell, &held) == STATE_OK);
    e = vm_execution_create_async(&vm, &f.functions[3], args, NULL, NULL, &error);
    if (!e) { assert(fault_triggered() && error); goto done; }
    VMExecutionStatus status = vm_execution_advance(e, 100);
    if (status != VM_WAITING) { assert(status == VM_TRAPPED && fault_triggered()); goto done; }
    state_abort(&held);
    assert(vm_execution_poll_network(e, 0));
    do { status = vm_execution_advance(e, 1); } while (status == VM_YIELDED);
    if (status != VM_COMPLETED) assert(status == VM_TRAPPED && fault_triggered());
    else assert(vm_execution_result(e)->kind == V_NAT);
 done:
    state_abort(&held);
    if (e) assert(vm_execution_destroy(e));
    if (cell) {
        assert(!cell->as.state.reservation);
        StateStatus status; read = state_read(cell, &status); assert(read && status == STATE_OK);
    }
    release(callback); typed_state_fixture_destroy(&f);
    release(read); release(cell);
}

static void typed_guard_allocations(void)
{
    TypedGuardFixture f;
    if (!typed_guard_fixture_init(&f)) {
        assert(fault_triggered()); typed_guard_fixture_destroy(&f); return;
    }
    VM vm = {.program = &f.program}; const char *error = NULL;
    Value *number = execute(&vm, &f.functions[0], NULL), *view = NULL, *record = NULL;
    Value *copy = NULL, *cell = NULL, *callback = NULL;
    VMSnapshotBudget *snapshots = NULL; VMExecution *e = NULL;
    if (!number) { assert(fault_triggered() && vm.error); goto done; }
    assert(vm_schema_convert(f.nat, f.range, number, &view) == SCHEMA_OK && view == number);
    if (vm_schema_record_create(f.box, &number, 1, &record) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    snapshots = vm_snapshot_budget_create(65536, 16, 128);
    if (!snapshots) { assert(fault_triggered()); goto done; }
    if (vm_snapshot_create(snapshots, f.box, record, &copy) != SNAPSHOT_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_state_create(f.state, number, &cell) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_callable_create(f.callback, 1, "transform", &callback) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    Value *args[] = {cell, callback};
    e = vm_execution_create_async(&vm, &f.functions[2], args, NULL, NULL, &error);
    if (!e) { assert(fault_triggered() && error); goto done; }
    VMExecutionStatus status;
    do { status = vm_execution_advance(e, 1); } while (status == VM_YIELDED);
    if (status != VM_COMPLETED) assert(status == VM_TRAPPED && fault_triggered());
    else assert(value_equal(vm_execution_result(e), number) == VALUE_EQUAL);
 done:
    if (e) assert(vm_execution_destroy(e));
    if (cell) assert(!cell->as.state.reservation);
    release(callback); release(record); release(view);
    typed_guard_fixture_destroy(&f);
    release(copy); release(cell); release(number); vm_snapshot_budget_release(snapshots);
}

static Value *domain_fault_fraction(unsigned numerator, unsigned denominator)
{
    PnBigInt n = {0}, d = {0}; Value *value = NULL; const char *error = NULL;
    if (pn_big_from_u64(&n, numerator) && pn_big_from_u64(&d, denominator)) value = value_rat(&n, &d, &error);
    pn_big_free(&n); pn_big_free(&d); return value;
}

static void typed_domain_guard_allocations(void)
{
    TypedDomainGuardFixture f;
    if (!typed_domain_guard_fixture_init(&f)) {
        assert(fault_triggered()); typed_domain_guard_fixture_destroy(&f); return;
    }
    Value *one = value_size(1), *two = value_size(2), *array = NULL, *pair = NULL, *widened = NULL;
    Value *a = NULL, *b = NULL, *rat_pair = NULL, *copy = NULL, *cell = NULL, *out = NULL;
    VMSnapshotBudget *snapshots = NULL;
    if (!one || !two) { assert(fault_triggered()); goto done; }
    Value *values[] = {one, two};
    array = value_sequence(V_ARRAY, values, 2);
    if (!array) { assert(fault_triggered()); goto done; }
    VMSchemaStatus status = vm_schema_convert(f.types[DG_SHORT], f.types[DG_EXACT], array, &out);
    assert(!out);
    if (status != SCHEMA_INVALID) { assert(fault_triggered() && status == SCHEMA_NO_MEMORY); goto done; }
    if (vm_schema_record_create(f.types[DG_PAIR_NAT], values, 2, &pair) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_convert(f.types[DG_ORDERED_NAT], f.types[DG_ORDERED_INT], pair, &widened) != SCHEMA_OK) {
        assert(fault_triggered()); goto done;
    }
    a = domain_fault_fraction(1, 3); b = domain_fault_fraction(2, 5);
    if (!a || !b) { assert(fault_triggered()); goto done; }
    Value *rat_values[] = {a, b};
    if (vm_schema_record_create(f.types[DG_PAIR_RAT], rat_values, 2, &rat_pair) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    bool matches = false;
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_RAT], rat_pair, &matches) == SCHEMA_OK && matches);
    snapshots = vm_snapshot_budget_create(65536, 32, 256);
    if (!snapshots) { assert(fault_triggered()); goto done; }
    if (vm_snapshot_create(snapshots, f.types[DG_ORDERED_RAT], rat_pair, &copy) != SNAPSHOT_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_state_create(f.types[DG_STATE_RAT], rat_pair, &cell) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    vm_schema_budget_close(f.budget);
    StateStatus state_status; out = state_read(cell, &state_status);
    assert(out == rat_pair && state_status == STATE_OK); release(out); out = NULL;
 done:
    release(out); release(widened); release(pair); release(array);
    typed_domain_guard_fixture_destroy(&f);
    release(cell); release(copy); release(rat_pair); release(a); release(b); release(one); release(two);
    vm_snapshot_budget_release(snapshots);
}

static unsigned void_fault_mode;
static void typed_void_allocations(void)
{
    TypedVoidFixture f;VM vm={0};VMExecution *execution=NULL;VMSchemaCall *call=NULL;VMSchemaHandle *type=NULL;
    Value *result=NULL,*closure=NULL,*record=NULL;
    if(!(void_fault_mode==3||void_fault_mode==4?typed_void_fixture_init_mode(&f,SIZE_MAX,true):typed_void_fixture_init(&f,SIZE_MAX))){assert(fault_triggered());goto done;}
    vm.program=&f.program;const char *error=NULL;
    if(void_fault_mode==0) {
        result=execute(&vm,&f.functions[0],NULL);if(!result)assert(fault_triggered());
    } else if(void_fault_mode==1||void_fault_mode==2) {
        execution=vm_execution_create_typed_pending(&vm,&f.functions[1],NULL,&f.types[VOID_COMPLETION],1,NULL,NULL,&error);
        if(!execution){assert(fault_triggered());goto done;}
        VMExecutionStatus state=vm_execution_advance(execution,1);
        if(state==VM_TRAPPED){assert(fault_triggered());goto done;}
        assert(state==VM_YIELDED);if(void_fault_mode==2)goto done;
        state=vm_execution_advance(execution,1);if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));else assert(state==VM_TRAPPED&&fault_triggered());
    } else if(void_fault_mode==3||void_fault_mode==4) {
        execution=vm_execution_create_async(&vm,&f.functions[0],NULL,NULL,NULL,&error);if(!execution){assert(fault_triggered());goto done;}
        VMExecutionStatus state=vm_execution_advance(execution,1);if(state==VM_TRAPPED){assert(fault_triggered());goto done;}
        assert(state==VM_YIELDED);if(void_fault_mode==4)goto done;
        for(size_t step=0;step<4&&state==VM_YIELDED;step++)state=vm_execution_advance(execution,1);
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));else assert(state==VM_TRAPPED&&fault_triggered());
    } else {
        if(vm_schema_call_create(f.program.schema_owner,1,&f.types[VOID_COMPLETION],1,&call)!=SCHEMA_OK){assert(fault_triggered());goto done;}
        if(vm_schema_resolve(f.program.schema_owner,VOID_T_RESULT_FN,1,&f.types[VOID_COMPLETION],1,&type)!=SCHEMA_OK){assert(fault_triggered());goto done;}
        if(vm_schema_closure_create(type,call,"result",NULL,0,&closure)!=SCHEMA_OK){assert(fault_triggered());goto done;}vm_schema_handle_release(type);type=NULL;
        if(vm_schema_resolve(f.program.schema_owner,VOID_T_CALLBACK,1,&f.types[VOID_COMPLETION],1,&type)!=SCHEMA_OK){assert(fault_triggered());goto done;}
        if(vm_schema_record_create(type,&closure,1,&record)!=SCHEMA_OK){assert(fault_triggered());goto done;}
    }
    if(!fault_triggered()){assert(!vm.error&&!error);if(void_fault_mode<5)assert(result&&result->kind==V_VOID);else assert(record&&value_schema(record)&&closure->as.named.schema_call);}
 done:
    if(execution)assert(vm_execution_destroy(execution));
    vm_schema_call_release(call);
    vm_schema_handle_release(type);
    typed_void_fixture_destroy(&f);
    release(result);release(record);release(closure);
}

static unsigned typed_nested_fault_mode;
static void typed_nested_allocations(void)
{
    unsigned mode = typed_nested_fault_mode / 2;
    TypedNestedFixture f;
    VMFailure failure = {0};
    VM vm = {0};
    Value *argument = NULL, *inputs[2] = {NULL, NULL}, *result = NULL;
    if (!typed_nested_fixture_init(&f, (typed_nested_fault_mode & 1) != 0)) {
        assert(fault_triggered()); goto done;
    }
    NestedBytes child = typed_nested_child(mode < 7 ? mode : 0);
    if (mode == 7) child.length = 6;
    if (mode == 8) typed_nested_remove_main(&child);
    argument = value_data(V_STR, (const uint8_t *)"explicit", 8);
    inputs[0] = value_data(V_BYTES, child.data, child.length);
    if (argument) inputs[1] = value_sequence(V_ARRAY, &argument, 1);
    if (!argument || !inputs[0] || !inputs[1]) { assert(fault_triggered()); goto done; }
    char *arguments[] = {"inherited"}, *environment[] = {"CHILD=value"};
    vm = (VM){.program = &f.program, .argc = 1, .argv = arguments,
        .environment = environment, .env_count = 1, .failure = &failure};
    result = execute(&vm, &f.functions[1], inputs);
    if (!fault_triggered()) {
        if (mode == 5 || mode >= 7) assert(!result && vm.error);
        else assert(result && result->kind == V_VOID && !vm.error);
        if (mode == 5) assert(failure.captured && failure.nested_depth == 1 && failure.count);
        if (mode >= 7) assert(failure.captured && !failure.nested_depth && failure.count == 1);
        if (result) assert(!failure.captured);
    }
    if (!result) assert(failure.captured);
    assert(vm.argv == arguments && vm.argc == 1 && vm.environment == environment && vm.env_count == 1);
    assert(!vm.execution && !vm.digests && !vm.gzip_streams && !vm.http_runtime);
 done:
    release(result); release(inputs[0]); release(inputs[1]); release(argument);
    typed_nested_fixture_destroy(&f);
}

static void compiler_helpers_io_allocations(void)
{
    size_t baseline = fault_live(), sites = 0;
    for (unsigned writing = 0; writing < 2; writing++) {
        for (size_t failure = 0; failure <= sites; failure++) {
            fault_reset(0);
            char path[] = "/tmp/panack-typed-helper-io-XXXXXX";
            int fd = mkstemp(path); assert(fd >= 0);
            assert(write(fd, "old", 3) == 3 && !close(fd));
            TypedCompilerHelpersFixture f;
            assert(typed_compiler_helpers_fixture_init(&f, writing ? "write_bytes" : "read_bytes", CH_STR, SIZE_MAX));
            const uint8_t bytes[] = {'n', 0, 'w'};
            Value *arguments[] = {value_data(V_STR, (const uint8_t *)path, strlen(path)), value_data(V_BYTES, bytes, sizeof(bytes))};
            assert(arguments[0] && arguments[1]);
            VM vm = {.program = &f.program};
            fault_reset(failure);
            Value *result = execute(&vm, &f.functions[1], arguments);
            if (!failure) {
                sites = fault_attempts();
                assert(result && !vm.error);
                if (writing) assert(result->kind == V_VOID);
                else assert(result->kind == V_BYTES && result->as.bytes.length == 3 && !memcmp(result->as.bytes.data, "old", 3));
            } else assert(fault_triggered());
            fault_reset(0);
            /* These scalar acknowledgements reuse Void and existing stack storage.
             * Do not assume a failed execution rolls back a dispatched write. */
            FILE *file = fopen(path, "rb"); assert(file);
            uint8_t actual[4]; size_t count = fread(actual, 1, sizeof(actual), file);
            assert(!fclose(file) && count == 3);
            assert(!memcmp(actual, "old", 3) || (writing && !memcmp(actual, bytes, 3)));
            if (!failure) assert(!memcmp(actual, writing ? (const void *)bytes : (const void *)"old", 3));
            release(result); release(arguments[0]); release(arguments[1]);
            typed_compiler_helpers_fixture_destroy(&f);
            assert(!unlink(path) && fault_live() == baseline);
        }
        sites = 0;
    }
}

static unsigned compiler_helpers_fault_mode;
static bool compiler_helpers_fault_wait(void *context, Value *value, const char **error)
{
    (void)error;
    assert(value->kind == V_RECORD && value_schema(value));
    (*(size_t *)context)++;
    return true;
}

static void typed_compiler_helpers_allocations(void)
{
    unsigned mode = compiler_helpers_fault_mode;
    TypedCompilerHelpersFixture f;
    VM vm = {0};
    VMExecution *execution = NULL;
    Value *number = NULL, *argument = NULL, *result = NULL;
    const char *error = NULL;
    size_t calls = 0;
    if (!typed_compiler_helpers_fixture_init(&f, mode == 3 ? "process_exit" : "print",
                                             CH_RECORD, SIZE_MAX)) {
        assert(fault_triggered());
        goto done;
    }
    vm.program = &f.program;
    number = value_size(7);
    if (!number) { assert(fault_triggered()); goto done; }
    if (mode == 3) argument = retain(number);
    else if (vm_schema_record_create(f.types[CH_RECORD], &number, 1, &argument) != SCHEMA_OK) {
        assert(fault_triggered()); goto done;
    }
    execution = vm_execution_create_pending(&vm, &f.functions[1], &argument,
                                             compiler_helpers_fault_wait, &calls, &error);
    if (!execution) { assert(fault_triggered()); goto done; }
    VMExecutionStatus state = vm_execution_advance(execution, 100);
    if (mode == 3) {
        if (!fault_triggered()) assert(state == VM_EXITED && vm_execution_exit_status(execution) == 7 && !vm_execution_result(execution) && !vm.error);
        goto done;
    }
    if (state == VM_WAITING) {
        assert(calls == 1);
        if (mode == 1) goto done; /* Cancel the registered wait. */
        assert(vm_execution_complete_print(execution, mode == 2 ? "print failed" : NULL));
        state = vm_execution_advance(execution, 100);
    }
    if (state == VM_COMPLETED) result = retain(vm_execution_result(execution));
    if (!fault_triggered()) {
        assert(!error && calls == 1);
        if (mode == 2) assert(state == VM_TRAPPED && vm.error);
        else assert(state == VM_COMPLETED && result && result->kind == V_VOID && !vm.error);
    }
 done:
    if (execution) assert(vm_execution_destroy(execution));
    release(result); release(argument); release(number);
    typed_compiler_helpers_fixture_destroy(&f);
}

static unsigned invocation_fault_mode;
static void typed_invocation_allocations(void)
{
    unsigned mode=invocation_fault_mode;
    const char *operation=mode==0?"host_sleep":mode<4?"host_sleep_async":mode==4||mode==9?"instant_now_async":mode==8?"host_arguments_async":"environment_lookup_async";
    TypedInvocationFixture f;VM vm={0};VMExecution *execution=NULL;Value *argument=NULL,*result=NULL,*raw=NULL,*clock=NULL;
    if(!typed_invocation_fixture_init(&f,operation,SIZE_MAX)){assert(fault_triggered());goto done;}
    char *environment[]={"PRESENT=value","EMPTY="},*arguments[]={"first","second"};
    vm=(VM){.program=&f.program,.environment=environment,.env_count=2,.argc=2,.argv=arguments};
    if(mode<4){argument=value_size(mode==3?0:1000000);if(argument)argument->kind=V_DURATION;}
    else if(mode>=5&&mode<=7){const char *key=mode==5?"PRESENT":mode==6?"MISSING":"EMPTY";argument=value_data(V_STR,(const uint8_t *)key,strlen(key));}
    if((mode<4||(mode>=5&&mode<=7))&&!argument){assert(fault_triggered());goto done;}
    const char *error=NULL;
    if(mode==9) {
        clock=named_value(V_VARIANT,"ClockUnavailable",NULL,NULL,0);if(!clock){assert(fault_triggered());goto done;}
        raw=named_value(V_VARIANT,"Error",NULL,&clock,1);if(!raw){assert(fault_triggered());goto done;}
        if(typed_host_result(f.types[INV_RESULT_INSTANT],raw,&result)!=SCHEMA_OK){assert(fault_triggered());goto done;}
    } else if(!mode)result=execute(&vm,&f.functions[1],&argument);
    else {
        execution=vm_execution_create_async(&vm,&f.functions[1],argument?&argument:NULL,NULL,NULL,&error);
        if(!execution){assert(fault_triggered());goto done;}
        if(mode==8)assert(vm_execution_enable_console(execution));
        VMExecutionStatus state=vm_execution_advance(execution,1000);
        if(mode==2){assert(state==VM_WAITING||(state==VM_TRAPPED&&fault_triggered()));goto done;}
        struct timespec delay={0,1000000};
        for(size_t i=0;i<5000&&(state==VM_WAITING||state==VM_YIELDED);i++){
            if(state==VM_WAITING){assert(vm_execution_poll_network(execution,1));nanosleep(&delay,NULL);}
            state=vm_execution_advance(execution,1000);
        }
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));else assert(state==VM_TRAPPED&&fault_triggered());
    }
    if(!fault_triggered()) {
        assert(result&&!vm.error&&!error);
        if(mode==8)assert(result->kind==V_ARRAY&&result->as.sequence.count==2&&result->as.sequence.items[0]->as.bytes.length==5&&!memcmp(result->as.sequence.items[0]->as.bytes.data,"first",5));
        else {
            assert(value_schema(result));const char *name=mode==9?"Error":mode==6?"None":mode==5||mode==7?"Some":"Ok";assert(!strcmp(result->as.named.name,name));
            if(mode==5||mode==7){Value *text=result->as.named.values[0];assert(text->kind==V_STR&&text->as.bytes.length==(mode==5?5u:0u));if(mode==5)assert(!memcmp(text->as.bytes.data,"value",5));}
            if(mode<4)assert(result->as.named.values[0]->kind==V_UNIT);
            if(mode==4)assert(result->as.named.values[0]->kind==V_INSTANT);
        }
    }
 done:
    release(result);release(raw);release(clock);release(argument);if(execution)assert(vm_execution_destroy(execution));typed_invocation_fixture_destroy(&f);
}

static unsigned staging_fault_mode;
static size_t staging_fault_entries(const char *path)
{
    DIR *dir=opendir(path);assert(dir);size_t count=0;struct dirent *entry;
    while((entry=readdir(dir)))if(strcmp(entry->d_name,".")&&strcmp(entry->d_name,".."))count++;
    assert(!closedir(dir));return count;
}
static void typed_staging_lost_acknowledgement(void)
{
    fault_reset(0);
    TypedStageFixture quota_fixture;assert(typed_stage_fixture_init(&quota_fixture,"stage_create",SIZE_MAX));
    size_t base=vm_schema_budget_used(quota_fixture.budget);typed_stage_fixture_destroy(&quota_fixture);
    for(unsigned header=0;header<2;header++) {
        assert(typed_stage_fixture_init(&quota_fixture,"stage_create",base+header*sizeof(ExtendedValue)));
        char root[]="/tmp/panack-stage-quota-XXXXXX";assert(mkdtemp(root));
        Value *path=value_data(V_PATH,(const uint8_t *)root,strlen(root));assert(path);VM vm={.program=&quota_fixture.program};
        Value *raw=filesystem_stage_resource_checked(&vm,"stage_create",&path),*checked=NULL;assert(raw&&!strcmp(raw->as.named.name,"Ok"));
        assert(filesystem_stage_result(&vm,quota_fixture.types[STG_RESULT_STAGE],raw,&checked)==SCHEMA_LIMIT&&!checked);
        assert(vm_schema_budget_used(quota_fixture.budget)==base&&!filesystem_stage_value_contract(raw->as.named.values[0]));
        filesystem_stage_discard_created(&vm,raw->as.named.values[0]);assert(!staging_fault_entries(root));
        release(raw);release(path);filesystem_stage_destroy(&vm);typed_stage_fixture_destroy(&quota_fixture);assert(!rmdir(root));
    }

    for(unsigned publish=0;publish<2;publish++) {
        TypedStageFixture f;assert(typed_stage_fixture_init(&f,publish?"stage_publish_async":"stage_create_async",SIZE_MAX));
        char root[]="/tmp/panack-stage-ack-XXXXXX";assert(mkdtemp(root));char destination[256];snprintf(destination,sizeof(destination),"%s/published",root);
        Value *path=value_data(V_PATH,(const uint8_t *)root,strlen(root)),*raw=NULL,*created=NULL,*args[3]={0};assert(path);
        VM vm={.program=&f.program};
        if(publish) {
            raw=filesystem_stage_resource_checked(&vm,"stage_create",&path);assert(raw);
            assert(filesystem_stage_result(&vm,f.types[STG_RESULT_STAGE],raw,&created)==SCHEMA_OK);release(raw);raw=NULL;
            args[0]=retain(created->as.named.values[0]);args[1]=value_data(V_PATH,(const uint8_t *)"published",9);args[2]=value_bool(false);assert(args[1]&&args[2]);
        } else args[0]=retain(path);
        const char *error=NULL;VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);assert(execution&&vm_execution_enable_filesystem(execution));
        assert(vm_execution_advance(execution,1000)==VM_WAITING);
        vm_schema_budget_close(f.budget); /* Retained contract exists; new checked headers cannot be charged. */
        VMExecutionStatus state=VM_WAITING;struct timespec delay={0,1000000};
        for(size_t i=0;i<5000&&state==VM_WAITING;i++){assert(vm_execution_poll_filesystem(execution));state=vm_execution_advance(execution,1000);nanosleep(&delay,NULL);}
        assert(state==VM_TRAPPED&&vm.error);
        if(publish) {
            struct stat info;assert(!stat(destination,&info)&&S_ISDIR(info.st_mode));
            vm.error=NULL;Value *stale=filesystem_stage_resource_call(&vm,"stage_path",args);assert(stale&&!strcmp(stale->as.named.name,"Error"));release(stale);
        }
        assert(vm_execution_destroy(execution));release(created);for(size_t i=0;i<3;i++)release(args[i]);release(path);typed_stage_fixture_destroy(&f);
        for(size_t i=0;i<5000&&(root_read_active_count()||filesystem_stage_pending_cleanup());i++)nanosleep(&delay,NULL);
        assert(!root_read_active_count()&&!filesystem_stage_pending_cleanup());
        assert(staging_fault_entries(root)==(publish?1u:0u));if(publish)assert(!rmdir(destination));assert(!rmdir(root));
    }
    fault_reset(0);
}

static void typed_staging_allocations(void)
{
    char directory[]="/tmp/panack-typed-stage-fault-XXXXXX";assert(mkdtemp(directory));
    TypedStageFixture f;VM vm={0};Value *path=NULL,*raw=NULL,*result=NULL;VMExecution *execution=NULL;
    if(!typed_stage_fixture_init(&f,staging_fault_mode<2?"stage_create":"stage_create_async",SIZE_MAX)){assert(fault_triggered());goto done;}
    vm.program=&f.program;path=value_data(V_PATH,(const uint8_t *)directory,strlen(directory));if(!path){assert(fault_triggered());goto done;}
    const char *error=NULL;
    if(staging_fault_mode==0) {
        raw=filesystem_stage_resource_checked(&vm,"stage_create",&path);
        if(!raw||strcmp(raw->as.named.name,"Ok")){assert(fault_triggered()&&!staging_fault_entries(directory));goto done;}
        if(filesystem_stage_result(&vm,f.types[STG_RESULT_STAGE],raw,&result)!=SCHEMA_OK) {
            assert(fault_triggered());filesystem_stage_discard_created(&vm,raw->as.named.values[0]);assert(!staging_fault_entries(directory));
        }
    } else if(staging_fault_mode==1)result=execute(&vm,&f.functions[1],&path);
    else {
        execution=vm_execution_create_async(&vm,&f.functions[1],&path,NULL,NULL,&error);
        if(!execution){assert(fault_triggered());goto done;}
        assert(vm_execution_enable_filesystem(execution));VMExecutionStatus state=vm_execution_advance(execution,1000);
        if(state==VM_TRAPPED){assert(fault_triggered());goto done;}
        assert(state==VM_WAITING);struct timespec delay={0,1000000};
        if(staging_fault_mode==2) {
            for(size_t i=0;i<5000&&!staging_fault_entries(directory)&&!fault_triggered();i++)nanosleep(&delay,NULL);
            assert(fault_triggered()||staging_fault_entries(directory)==1);goto done;
        }
        for(size_t i=0;i<5000&&(state==VM_WAITING||state==VM_YIELDED);i++) {
            if(state==VM_WAITING){assert(vm_execution_poll_filesystem(execution));nanosleep(&delay,NULL);}
            state=vm_execution_advance(execution,1);
        }
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));else assert(state==VM_TRAPPED&&fault_triggered());
    }
    if(!fault_triggered())assert(result&&value_schema(result)&&!vm.error&&!error&&!strcmp(result->as.named.name,"Ok")&&result->as.named.values[0]->kind==V_DIRECTORY_STAGE);
 done:
    release(result);release(raw);release(path);
    if(execution)assert(vm_execution_destroy(execution));else filesystem_stage_destroy(&vm);
    typed_stage_fixture_destroy(&f);
    struct timespec delay={0,1000000};for(size_t i=0;i<5000&&(root_read_active_count()||filesystem_stage_pending_cleanup());i++)nanosleep(&delay,NULL);
    assert(!root_read_active_count()&&!filesystem_stage_pending_cleanup()&&!staging_fault_entries(directory));assert(!rmdir(directory));
}

static unsigned cpu_fault_mode;
static void typed_cpu_resource_allocations(void)
{
    bool ordinary=cpu_fault_mode>=4,gzip=cpu_fault_mode%4>=2,mutation=cpu_fault_mode%2;TypedCpuFixture f;
    const char *operation=gzip?(mutation?"gzip_decoder_decode_async":"gzip_decoder_create_async"):(mutation?"sha256_update_async":"sha256_create_async");
    VM vm={0};Value *limit=NULL,*created=NULL,*ordinary_result=NULL,*args[3]={0};VMExecution *execution=NULL;
    if(ordinary)operation=gzip?(mutation?"gzip_decoder_decode":"gzip_decoder_create"):(mutation?"sha256_update":"sha256_create");
    if(!typed_cpu_fixture_init(&f,operation,SIZE_MAX)){assert(fault_triggered());goto done;}
    vm.program=&f.program;limit=value_size(1024);if(!limit){assert(fault_triggered());goto done;}
    if(mutation) {
        created=gzip?gzip_resource_checked(&vm,"gzip_decoder_create",&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,"sha256_create",NULL,f.types[CPU_RESULT_SHA]);
        if(!created||strcmp(created->as.named.name,"Ok")){assert(fault_triggered());goto done;}
        args[0]=retain(created->as.named.values[0]);
        static const uint8_t compressed[]={31,139,8,0,0,0,0,0,0,3,203,72,205,201,201,7,0,134,166,16,54,5,0,0,0};
        args[1]=value_data(V_BYTES,gzip?compressed:(const uint8_t *)"abc",gzip?sizeof(compressed):3);
        if(gzip)args[2]=value_bool(true);
        if(!args[1]||(gzip&&!args[2])){assert(fault_triggered());goto done;}
    } else if(gzip)args[0]=retain(limit);
    const char *error=NULL;VMExecutionStatus state;
    if(ordinary){ordinary_result=execute(&vm,&f.functions[1],args);state=ordinary_result?VM_COMPLETED:VM_TRAPPED;}
    else {
        execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);
        if(!execution){assert(fault_triggered());goto done;}
        state=vm_execution_advance(execution,1000);
        if(state==VM_YIELDED)state=vm_execution_advance(execution,1000);
    }
    if(state==VM_COMPLETED) {
        Value *result=ordinary?ordinary_result:vm_execution_result(execution);assert(result&&value_schema(result));
        if(!fault_triggered()) {
            assert(!vm.error&&!error&&!strcmp(result->as.named.name,"Ok"));Value *payload=result->as.named.values[0];
            if(!mutation){assert(payload->kind==(gzip?V_GZIP_DECODER:V_SHA256_CONTEXT));assert((gzip?payload->as.gzip.slot:payload->as.sha256.slot)==0);}
            else if(!gzip)assert(payload->kind==V_UNIT);
            else {
                Value *consumed=payload->as.named.values[0],*data=payload->as.named.values[1],*finished=payload->as.named.values[2];
                size_t consumed_count=0;assert(value_index(consumed,&consumed_count)&&consumed_count==25&&data->as.bytes.length==5&&!memcmp(data->as.bytes.data,"hello",5)&&finished->as.boolean);
            }
        }
    }
    else {
        assert(state==VM_TRAPPED&&fault_triggered());
        if(mutation&&!ordinary) {
            /* Failed admission preserves original state; lost acknowledgements
             * must not leave successful mutation usable through an alias. */
            vm.error=NULL;Value *probe=gzip?gzip_resource_call(&vm,"gzip_decoder_decode",args):digest_resource_call(&vm,"sha256_finish",args);assert(probe);
            if(!strcmp(probe->as.named.name,"Error")) {
                Value *code=probe->as.named.values[0]->as.named.values[1];
                assert(code->as.bytes.length==14&&!memcmp(code->as.bytes.data,"invalid_handle",14));
            } else if(gzip) {
                Value *data=probe->as.named.values[0]->as.named.values[1];assert(data->as.bytes.length==5&&!memcmp(data->as.bytes.data,"hello",5));
            } else {
                static const uint8_t empty[]={0xe3,0xb0,0xc4,0x42,0x98,0xfc,0x1c,0x14,0x9a,0xfb,0xf4,0xc8,0x99,0x6f,0xb9,0x24,0x27,0xae,0x41,0xe4,0x64,0x9b,0x93,0x4c,0xa4,0x95,0x99,0x1b,0x78,0x52,0xb8,0x55};
                Value *data=probe->as.named.values[0];assert(data->as.bytes.length==sizeof(empty)&&!memcmp(data->as.bytes.data,empty,sizeof(empty)));
            }
            release(probe);
        }
    }
 done:
    if(execution)assert(vm_execution_destroy(execution));else {digest_destroy(&vm);gzip_stream_destroy(&vm);}
    release(ordinary_result);release(limit);release(created);for(size_t i=0;i<3;i++)release(args[i]);typed_cpu_fixture_destroy(&f);
}

static void typed_console_input_faults(void)
{
    fault_reset(0);int saved=dup(STDIN_FILENO);assert(saved>=0);
    for(unsigned async=0;async<2;async++) {
        TypedFilesystemFixture f;assert(typed_filesystem_fixture_init(&f,async?"console_input_async":"console_input",FS_RESULT_INPUT,SIZE_MAX));
        Value *limit=value_size(1);assert(limit);size_t baseline=fault_live(),count=0;
        for(size_t failure=0;failure<=count;failure++) {
            int input[2];assert(!pipe(input)&&dup2(input[0],STDIN_FILENO)>=0&&!close(input[0]));
            assert(write(input[1],"x",1)==1&&!close(input[1]));
            VM vm={.program=&f.program};Value *result=NULL;const char *error=NULL;
            fault_reset(failure);
            if(!async)result=execute(&vm,&f.functions[1],&limit);
            else {
                VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],&limit,NULL,NULL,&error);
                if(execution) {
                    assert(vm_execution_enable_console_input(execution));VMExecutionStatus state=VM_YIELDED;
                    struct timespec delay={0,1000000};
                    for(size_t i=0;i<5000&&(state==VM_YIELDED||state==VM_WAITING);i++) {
                        if(state==VM_WAITING){assert(vm_execution_poll_console_input(execution));nanosleep(&delay,NULL);}
                        state=vm_execution_advance(execution,1);
                    }
                    if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));
                    else assert(state==VM_TRAPPED);
                    assert(vm_execution_destroy(execution));
                }
            }
            if(!failure) {
                assert(result&&value_schema(result)&&!vm.error&&!error);
                assert(!strcmp(result->as.named.name,"Ok"));
                Value *some=result->as.named.values[0];
                assert(!strcmp(some->as.named.name,"Some")&&some->as.named.values[0]->as.bytes.length==1&&some->as.named.values[0]->as.bytes.data[0]=='x');
                count=fault_attempts();
            } else {assert(fault_triggered());sweeps++;}
            bool delivered=result!=NULL;if(delivered)assert(value_schema(result));
            release(result);fault_reset(0);
            VM retry={0};Value *recovered=console_input_call(&retry,"console_input",&limit);assert(recovered&&!retry.error);
            Value *option=recovered->as.named.values[0];
            if(delivered)assert(!strcmp(option->as.named.name,"None"));
            else {
                assert(!strcmp(option->as.named.name,"Some")&&option->as.named.values[0]->as.bytes.length==1&&option->as.named.values[0]->as.bytes.data[0]=='x');
                release(recovered);recovered=console_input_call(&retry,"console_input",&limit);assert(recovered&&!strcmp(recovered->as.named.values[0]->as.named.name,"None"));
            }
            release(recovered);assert(!console_read_active_count()&&fault_live()==baseline);
        }
        release(limit);typed_filesystem_fixture_destroy(&f);
    }
    assert(dup2(saved,STDIN_FILENO)>=0&&!close(saved));fault_reset(0);
}
static unsigned console_process_fault_mode;
static void typed_console_process_allocations(void)
{
    TypedFilesystemFixture f;bool output=console_process_fault_mode==2;
    Value *args[7]={0};VMExecution *execution=NULL;
    if(!typed_filesystem_fixture_init(&f,output?"console_output_async":"process_run_isolated_async",output?FS_RESULT_UNIT:FS_RESULT_PROCESS,SIZE_MAX)){assert(fault_triggered());goto done;}
    if(output) {
        args[0]=value_data(V_STR,(const uint8_t *)"",0);args[1]=value_bool(false);args[2]=value_bool(false);
        if(!args[0]||!args[1]||!args[2]){assert(fault_triggered());goto done;}
    } else if(!typed_process_arguments(args,"printf hello; printf error >&2")){assert(fault_triggered());goto done;}
    if(console_process_fault_mode==1) {
        release(args[0]);args[0]=value_data(V_PATH,(const uint8_t *)"/panack-no-such-executable",strlen("/panack-no-such-executable"));
        if(!args[0]){assert(fault_triggered());goto done;}
    }
    VM vm={.program=&f.program};const char *error=NULL;
    execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);
    if(!execution){assert(fault_triggered());goto done;}
    assert(output?vm_execution_enable_console(execution):vm_execution_enable_process(execution));
    VMExecutionStatus state=VM_YIELDED;struct timespec delay={0,1000000};
    for(size_t i=0;i<5000&&(state==VM_YIELDED||state==VM_WAITING);i++){
        if(state==VM_WAITING){assert(vm_execution_poll_network(execution,1));nanosleep(&delay,NULL);}
        state=vm_execution_advance(execution,1);
    }
    if(state==VM_COMPLETED)assert(vm_execution_result(execution)&&value_schema(vm_execution_result(execution)));
    else assert(state==VM_TRAPPED&&fault_triggered());
 done:
    if(execution)assert(vm_execution_destroy(execution));
    for(size_t i=0;i<7;i++)release(args[i]);
    typed_filesystem_fixture_destroy(&f);process_async_drain();
    struct timespec wait={0,1000000};for(size_t i=0;i<5000&&console_write_active_count();i++)nanosleep(&wait,NULL);
    assert(!console_write_active_count()&&!process_async_active_count());
}

static unsigned filesystem_fault_mode;
static void typed_filesystem_allocations(void)
{
    char directory[]="/tmp/panack-typed-fs-fault-XXXXXX";assert(mkdtemp(directory));
    TypedFilesystemFixture f;Value *path=NULL,*result=NULL;VMExecution *execution=NULL;
    unsigned mode=filesystem_fault_mode%3;bool folder=filesystem_fault_mode>=3;
    const char *operation=folder?(mode?"fs_temp_directory_async":"fs_temp_directory"):(mode?"fs_temp_file_async":"fs_temp_file");
    const char *cleanup=folder?"fs_temp_directory":"fs_temp_file";
    if(!typed_filesystem_fixture_init(&f,operation,FS_RESULT_PATH,SIZE_MAX)) {
        assert(fault_triggered());goto done;
    }
    path=value_data(V_PATH,(const uint8_t *)directory,strlen(directory));if(!path){assert(fault_triggered());goto done;}
    VM vm={.program=&f.program};const char *error=NULL;
    if(!mode) {
        result=execute(&vm,&f.functions[1],&path);
        if(result){assert(value_schema(result)&&!strcmp(result->as.named.name,"Ok"));host_temporary_discard(cleanup,result);}
        else assert(fault_triggered());
    } else {
        execution=vm_execution_create_async(&vm,&f.functions[1],&path,NULL,NULL,&error);
        if(!execution){assert(fault_triggered());goto done;}
        assert(vm_execution_enable_filesystem(execution));
        VMExecutionStatus state=vm_execution_advance(execution,2);
        if(state==VM_TRAPPED){assert(fault_triggered());goto done;}
        assert(state==VM_WAITING);
        if(mode==1)goto done;
        struct timespec delay={0,1000000};
        for(size_t i=0;i<5000&&(state==VM_WAITING||state==VM_YIELDED);i++) {
            if(state==VM_WAITING){assert(vm_execution_poll_filesystem(execution));nanosleep(&delay,NULL);}
            state=vm_execution_advance(execution,1);
        }
        if(state==VM_COMPLETED){result=retain(vm_execution_result(execution));assert(result&&value_schema(result));host_temporary_discard(cleanup,result);}
        else assert(state==VM_TRAPPED&&fault_triggered());
    }
 done:
    release(result);release(path);if(execution)assert(vm_execution_destroy(execution));
    typed_filesystem_fixture_destroy(&f);
    struct timespec delay={0,1000000};for(size_t i=0;i<5000&&root_read_active_count();i++)nanosleep(&delay,NULL);
    assert(!root_read_active_count());DIR *dir=opendir(directory);assert(dir);struct dirent *entry;
    while((entry=readdir(dir)))assert(!strcmp(entry->d_name,".")||!strcmp(entry->d_name,".."));
    assert(!closedir(dir)&&!rmdir(directory));
}

static void typed_filesystem_result_allocations(void)
{
    TypedFilesystemFixture f;if(!typed_filesystem_fixture_init(&f,"fs_metadata",FS_RESULT_METADATA,SIZE_MAX)){assert(fault_triggered());typed_filesystem_fixture_destroy(&f);return;}
    Value *path=value_data(V_PATH,(const uint8_t *)"/",1),*raw=NULL,*checked=NULL;
    if(!path){assert(fault_triggered());goto done;}
    VM vm={0};raw=host_capability_call(&vm,"fs_metadata",&path);
    if(!raw){assert(fault_triggered());goto done;}
    if(typed_host_result(f.types[FS_RESULT_METADATA],raw,&checked)!=SCHEMA_OK)assert(fault_triggered());
 done:
    release(path);release(raw);release(checked);typed_filesystem_fixture_destroy(&f);
}

static void typed_arithmetic_guard_allocations(void)
{
    TypedArithmeticGuardFixture f;
    if (!typed_arithmetic_guard_fixture_init(&f)) {
        assert(fault_triggered()); typed_arithmetic_guard_fixture_destroy(&f); return;
    }
    Value *six = value_size(6), *seven = value_size(7), *box = NULL, *cell = NULL, *copy = NULL;
    VMSnapshotBudget *snapshots = NULL;
    if (!six || !seven) { assert(fault_triggered()); goto done; }
    bool matches = false; size_t before = fault_attempts();
    assert(vm_schema_runtime_check(f.integer_guard, six, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.integer_guard, seven, &matches) == SCHEMA_OK && !matches);
    assert(fault_attempts() == before); /* Arithmetic admission allocates nothing. */
    if (vm_schema_record_create(f.box, &six, 1, &box) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_state_create(f.state, six, &cell) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    snapshots = vm_snapshot_budget_create(65536, 16, 128);
    if (!snapshots) { assert(fault_triggered()); goto done; }
    if (vm_snapshot_create(snapshots, f.box, box, &copy) != SNAPSHOT_OK) { assert(fault_triggered()); goto done; }
    vm_schema_budget_close(f.budget);
    StateReservation held = {0}; before = fault_attempts();
    assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, seven) == STATE_INVALID);
    state_abort(&held); assert(fault_attempts() == before);
 done:
    release(box); typed_arithmetic_guard_fixture_destroy(&f);
    release(copy); release(cell); release(six); release(seven); vm_snapshot_budget_release(snapshots);
}

static void typed_decimal_guard_allocations(void)
{
    TypedArithmeticGuardFixture f;
    if (!typed_decimal_guard_fixture_init(&f)) {
        assert(fault_triggered()); typed_arithmetic_guard_fixture_destroy(&f); return;
    }
    PnBigInt first = {0}, second = {0};
    if (!pn_big_from_u64(&first, 100) || !pn_big_from_u64(&second, 2)) {
        assert(fault_triggered()); pn_big_free(&first); pn_big_free(&second); typed_arithmetic_guard_fixture_destroy(&f); return;
    }
    Value *six = value_decimal(&first, -2), *seven = value_decimal(&second, 0), *box = NULL, *cell = NULL, *copy = NULL;
    pn_big_free(&first); pn_big_free(&second);
    VMSnapshotBudget *snapshots = NULL;
    if (!six || !seven) { assert(fault_triggered()); goto done; }
    bool matches = false; size_t before = fault_attempts();
    assert(vm_schema_runtime_check(f.integer_guard, six, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.integer_guard, seven, &matches) == SCHEMA_OK && !matches);
    assert(fault_attempts() == before); /* Arithmetic admission allocates nothing. */
    if (vm_schema_record_create(f.box, &six, 1, &box) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    if (vm_schema_state_create(f.state, six, &cell) != SCHEMA_OK) { assert(fault_triggered()); goto done; }
    snapshots = vm_snapshot_budget_create(65536, 16, 128);
    if (!snapshots) { assert(fault_triggered()); goto done; }
    if (vm_snapshot_create(snapshots, f.box, box, &copy) != SNAPSHOT_OK) { assert(fault_triggered()); goto done; }
    vm_schema_budget_close(f.budget);
    StateReservation held = {0}; before = fault_attempts();
    assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, seven) == STATE_INVALID);
    state_abort(&held); assert(fault_attempts() == before);
 done:
    release(box); typed_arithmetic_guard_fixture_destroy(&f);
    release(copy); release(cell); release(six); release(seven); vm_snapshot_budget_release(snapshots);
}

static bool typed_tcp_ready_failure;
static void typed_tcp_allocations(void)
{
    TypedTcpFixture f;
    if(!typed_tcp_fixture_init(&f)) { assert(fault_triggered()); typed_tcp_fixture_destroy(&f); return; }
    VM vm={.program=&f.program}; Value *callback=NULL,*readiness=NULL,*context=NULL,*address=NULL,*port_value=NULL,*checked=NULL;
    VMTcpServer *server=NULL; int peer=-1;
    static char message[]={'a',0,'b',0};
    f.echo[0]=(Instruction){.op=OP_CONST,.constant={.tag=3,.text=message,.text_length=3}};
    f.echo[1].arity=1;
    const char *error=NULL;
    if(!verify(&f.program,&error)) { assert(fault_triggered()); goto done; }
    if(vm_schema_callable_create(f.types[TCP_CALLBACK],1,"peer",&callback)!=SCHEMA_OK) { assert(fault_triggered()); goto done; }
    address=value_data(V_STR,(const uint8_t *)"127.0.0.1",9);
    if(!address) { assert(fault_triggered()); goto done; }
    struct sockaddr_in socket_address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    int reservation=socket(AF_INET,SOCK_STREAM,0); assert(reservation>=0);
    assert(!bind(reservation,(struct sockaddr *)&socket_address,sizeof(socket_address)));
    socklen_t length=sizeof(socket_address);
    assert(!getsockname(reservation,(struct sockaddr *)&socket_address,&length)); close(reservation);
    size_t port=ntohs(socket_address.sin_port);
    if(typed_tcp_ready_failure) {
        if(vm_schema_callable_create(f.types[TCP_READY_CALLBACK],2,"ready",&readiness)!=SCHEMA_OK) { assert(fault_triggered()); goto done; }
        port_value=value_size(port); if(!port_value) { assert(fault_triggered()); goto done; }
        Value *fields[]={address,port_value};
        if(vm_schema_record_create(f.types[TCP_READY],fields,2,&context)!=SCHEMA_OK) { assert(fault_triggered()); goto done; }
        Value *bytes=value_data(V_BYTES,NULL,0);
        if(!bytes) { assert(fault_triggered()); goto done; }
        VMTcpServiceLimits limits={1,16,16,100,0};
        server=tcp_server_start_service(&vm,(VMCallable){&f.functions[1],callback},bytes,address,port,limits,false);
        release(bytes);
        if(server && !tcp_server_done(server)) assert(tcp_server_set_ready_handler(server,(VMCallable){&f.functions[2],readiness},context,false));
    } else {
        VMTcpServerLimits limits={1,1,16,16,100,100,1000};
        server=tcp_server_start(&vm,(VMCallable){&f.functions[1],callback},address,port,limits,false);
        if(server && !tcp_server_done(server)) {
            peer=socket(AF_INET,SOCK_STREAM,0); assert(peer>=0);
            assert(!connect(peer,(struct sockaddr *)&socket_address,sizeof(socket_address)));
            assert(write(peer,"x",1)==1 && !shutdown(peer,SHUT_WR));
        }
    }
    if(!server) { assert(fault_triggered()); goto done; }
    for(size_t turn=0;turn<2000 && !tcp_server_done(server);turn++) {
        tcp_server_poll(server,0); tcp_server_advance(server,1);
    }
    assert(tcp_server_done(server));
    if(tcp_server_error(server)) { assert(fault_triggered()); goto done; }
    if(typed_tcp_result(f.types[typed_tcp_ready_failure?TCP_RESULT_SUMMARY:TCP_RESULT_OUTCOMES],tcp_server_result(server),&checked)!=SCHEMA_OK) {
        assert(fault_triggered()); goto done;
    }
    if(typed_tcp_ready_failure) assert(!strcmp(checked->as.named.name,"Error"));
    else {
        Value *outcome=checked->as.named.values[0]->as.sequence.items[0];
        assert(!strcmp(outcome->as.named.name,"Error") && value_schema(outcome));
        Value *payload=outcome->as.named.values[0];
        assert(payload->as.bytes.length==3 && !memcmp(payload->as.bytes.data,message,3));
    }
 done:
    if(peer>=0) close(peer);
    tcp_server_destroy(server); release(checked);release(callback);release(readiness);release(context);release(address);release(port_value);
    typed_tcp_fixture_destroy(&f);
}

static size_t typed_http_cancel;
static void typed_http_allocations(void)
{
    TypedHttpFixture f;
    if(!typed_http_fixture_init(&f)){assert(fault_triggered());typed_http_fixture_destroy(&f);return;}
    VM vm={.program=&f.program};Value *address=NULL,*port=NULL,*state=NULL,*worker=NULL,*handler=NULL,*method=NULL,*path=NULL;
    VMTcpServer *server=NULL;int peer=-1;bool received=false,reached=false;
    address=value_data(V_STR,(const uint8_t *)"127.0.0.1",9);if(!address){assert(fault_triggered());goto done;}
    struct sockaddr_in socket_address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    int reservation=socket(AF_INET,SOCK_STREAM,0);assert(reservation>=0);
    assert(!bind(reservation,(struct sockaddr *)&socket_address,sizeof(socket_address)));
    socklen_t length=sizeof(socket_address);assert(!getsockname(reservation,(struct sockaddr *)&socket_address,&length));close(reservation);
    port=value_size(ntohs(socket_address.sin_port));if(!port){assert(fault_triggered());goto done;}
    state=typed_http_server(&f,address,port);if(!state){assert(fault_triggered());goto done;}
    if(vm_schema_callable_create(f.types[HTTP_WORKER],2,"worker",&worker)!=SCHEMA_OK ||
       vm_schema_callable_create(f.types[HTTP_HANDLER],0,"handler",&handler)!=SCHEMA_OK){assert(fault_triggered());goto done;}
    method=value_data(V_STR,(const uint8_t *)"GET",3);path=value_data(V_STR,(const uint8_t *)"/",1);
    if(!method||!path){assert(fault_triggered());goto done;}
    if(!http_state_register(state->as.http_state,method,path,handler)){assert(fault_triggered());goto done;}
    server=tcp_server_start_http(&vm,(VMCallable){&f.functions[2],worker},state,false);
    if(!server){assert(fault_triggered());goto done;}
    if(tcp_server_error(server)){assert(fault_triggered());goto done;}
    if(typed_http_cancel==1)goto done;
    peer=socket(AF_INET,SOCK_STREAM,0);assert(peer>=0);
    assert(!connect(peer,(struct sockaddr *)&socket_address,sizeof(socket_address)));
    assert(fcntl(peer,F_SETFL,O_NONBLOCK)==0);
    assert(write(peer,"GET / HTTP/1.0\r\n\r\n",18)==18);
    size_t descriptors=fault_descriptors(),listener_charge=vm_schema_budget_used(f.budget);
    for(size_t turn=0;turn<2000&&!received&&!tcp_server_error(server);turn++){
        tcp_server_poll(server,0);
        if(typed_http_cancel==2&&fault_descriptors()>descriptors){reached=true;goto done;}
        tcp_server_advance(server,1);
        if(typed_http_cancel==3&&vm_schema_budget_used(f.budget)>listener_charge){reached=true;goto done;}
        char response[512];ssize_t count=read(peer,response,sizeof(response));
        if(count>0)received=true;
        else if(count==0)break;
        else if(errno==ECONNRESET)break;
        else assert(errno==EAGAIN||errno==EWOULDBLOCK||errno==EINTR);
    }
    if(tcp_server_error(server)){assert(fault_triggered());goto done;}
    assert(received||fault_triggered());
 done:
    if(typed_http_cancel>=2&&!fault_triggered())assert(reached);
    if(peer>=0)close(peer);
    tcp_server_destroy(server);
    release(state);release(address);release(port);release(worker);release(handler);release(method);release(path);
    typed_http_fixture_destroy(&f);
    /* HTTP error logging uses a detached bounded console write. Quiesce it
     * before the allocation baseline and next injected allocation schedule. */
    struct timespec delay={.tv_nsec=1000000};
    for(size_t i=0;i<5000&&console_write_active_count();i++)nanosleep(&delay,NULL);
    assert(!console_write_active_count());
}

static bool typed_http_transport_complete;
static void typed_http_transport_allocations(void)
{
    TypedHttpTransportFixture f;
    if(!typed_http_transport_fixture_init(&f)){assert(fault_triggered());typed_http_transport_fixture_destroy(&f);return;}
    VM vm={.program=&f.program};Value *args[6]={0},*opened=NULL;VMExecution *execution=NULL;
    int reservation=-1;
    if(!typed_http_transport_arguments(args)){assert(fault_triggered());goto done;}
    if(typed_http_transport_complete){
        /* Keep the loopback port bound but never listen. No process can claim
         * it, so the pending connect deterministically completes with refusal. */
        reservation=socket(AF_INET,SOCK_STREAM,0);assert(reservation>=0);
        struct sockaddr_in address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
        assert(!bind(reservation,(struct sockaddr *)&address,sizeof(address)));
        socklen_t length=sizeof(address);assert(!getsockname(reservation,(struct sockaddr *)&address,&length));
        Value *port=value_size(ntohs(address.sin_port));
        if(!port){assert(fault_triggered());goto done;}
        release(args[1]);args[1]=port;
    }
    opened=http_stream_open_checked(&vm,args,true,f.types[TRANSPORT_RESULT_STREAM]);
    if(!opened){
        assert(fault_triggered());vm.error=NULL;
        opened=http_stream_open_checked(&vm,args,true,f.types[TRANSPORT_RESULT_STREAM]);
        assert(opened);
    }
    assert(!strcmp(opened->as.named.name,"Ok"));
    Value *stream=opened->as.named.values[0];assert(value_schema(stream)&&stream->as.http_stream.slot==0);
    const char *error=NULL;
    execution=vm_execution_create_async(&vm,&f.functions[1],&stream,NULL,NULL,&error);
    if(!execution){assert(fault_triggered());goto done;}
    assert(vm_execution_enable_tcp(execution));
    VMExecutionStatus status=vm_execution_advance(execution,10);
    assert(status==VM_WAITING||(status==VM_TRAPPED&&fault_triggered()));
    if(typed_http_transport_complete){
        for(size_t turn=0;status==VM_WAITING&&turn<10000;turn++){
            assert(vm_execution_poll_network(execution,1));
            status=vm_execution_advance(execution,10);
        }
        if(status==VM_COMPLETED){
            Value *result=vm_execution_result(execution);bool matches=false;
            assert(result&&value_schema(result)&&!strcmp(result->as.named.name,"Error")&&
                vm_schema_runtime_check(f.types[TRANSPORT_RESULT_BYTES],result,&matches)==SCHEMA_OK&&matches);
        }else assert(status==VM_TRAPPED&&fault_triggered());
    }
 done:
    assert(vm_execution_destroy(execution));http_stream_destroy(&vm);
    if(reservation>=0)close(reservation);
    for(size_t i=0;i<6;i++)release(args[i]);
    typed_http_transport_fixture_destroy(&f);release(opened);
}

static void named_storage_allocation_boundaries(void)
{
    const size_t counts[] = {0, 1, 33};
    for (unsigned kind = 0; kind < 2; kind++) for (size_t c = 0; c < 3; c++) {
        fault_reset(0);
        Value *child = value_size(42);
        assert(child);
        Value *items[33];
        char *names[33];
        for (size_t i = 0; i < 33; i++) { items[i] = child; names[i] = "field"; }
        size_t live = fault_live(), count = counts[c];
        for (size_t fail = 0; fail <= 1; fail++) {
            fault_reset(fail);
            Value *result = named_value(kind ? V_VARIANT : V_RECORD, "Name", names, items, count);
            if (fail) {
                assert(!result && fault_triggered() && fault_attempts() == fail);
                assert(child->refs == 1 && fault_live() == live);
            } else {
                assert(result && !fault_triggered() && fault_attempts() == 1);
                assert(child->refs == 1 + count && fault_live() == live + 1);
                assert(!strcmp(result->as.named.name, "Name"));
                release(result);
                assert(child->refs == 1 && fault_live() == live);
            }
        }
        fault_reset(1);
        assert(!named_value(V_RECORD, "Overflow", names, items, SIZE_MAX));
        assert(!fault_attempts() && !fault_triggered() && child->refs == 1 && fault_live() == live);
        fault_reset(0);
        release(child);
        assert(!fault_live());
    }
}

static void pace_expect(VM *vm, VMSchemaHandle *result, uint64_t tick,
                        uint64_t deadline, size_t expected, bool error)
{
    PnBigInt ticks={0};
    assert(pn_big_from_u64(&ticks,deadline));
    Value *args[]={value_data(V_STR,(const uint8_t *)"fifo",4),value_size(50),value_big(V_INSTANT,&ticks)};
    pn_big_free(&ticks);
    fault_monotonic_time(tick);
    Value *out=vm_crawl_pacing_until(vm,args,result);
    size_t observed=SIZE_MAX;
    assert(out && !strcmp(out->as.named.name,error?"Error":"Ok"));
    if(error) assert(out->as.named.values[0]->as.bytes.length==27 &&
        !memcmp(out->as.named.values[0]->as.bytes.data,"crawl site deadline expired",27));
    else assert(value_index(out->as.named.values[0],&observed) && observed==expected);
    release(out);
    for(size_t i=0;i<3;i++) release(args[i]);
}
static void crawl_pacing_clock_contracts(void)
{
    fault_reset(0);
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 1, 0, 0, 0},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 2}};
    uint32_t arguments[] = {0, 1}, binders[] = {2}, payloads[] = {2, 3};
    VMSchemaRecord record = {SCHEMA_TOOLCHAIN, "", "", "core.panack", "Result", 0, 0, 0, false};
    VMSchemaInput input = {&record, 1, types, 5, arguments, 2, NULL, 0, binders, 1};
    VMSchemaEnum group = {0, 0, 2};
    VMSchemaVariant choices[] = {{"Ok", 0, 1}, {"Error", 1, 1}};
    VMSchemaVariants variants = {&group, 1, choices, 2, payloads, 2};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    VMSchemaStatus status;
    VMSchemaFunctions functions = {0};
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, &functions, &variants, &status);
    VMSchemaHandle *result = NULL;
    assert(owner && vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &result) == SCHEMA_OK);
    VM vm = {.crawl_pacing = vm_crawl_pacing_create()};
    assert(vm.crawl_pacing);
    VM peer = {.crawl_pacing = vm.crawl_pacing};
    Value *args[] = {value_data(V_STR, (const uint8_t *)"origin", 6), value_size(50)};
    /* Repeated waits reserve nothing; rounding must never admit a nanosecond early.
     * A late caller starts a fresh interval, rather than consuming an old slot. */
    const uint64_t ticks[] = {1000000000, 1000000000, 1000000001, 1049999999,
        1050000000, 1099999999, 1100000000, 1300000000, 1349999999, 1350000000};
    const size_t waits[] = {0, 50, 50, 1, 0, 1, 0, 0, 1, 0};
    for (size_t i = 0; i < sizeof(ticks)/sizeof(*ticks); i++) {
        fault_monotonic_time(ticks[i]);
        Value *observed = vm_crawl_pacing_call(i % 2 ? &peer : &vm, args, result);
        size_t wait = SIZE_MAX;
        assert(observed && !strcmp(observed->as.named.name, "Ok"));
        assert(value_index(observed->as.named.values[0], &wait) && wait == waits[i]);
        release(observed);
    }
    VM later={.crawl_pacing=vm.crawl_pacing};
    /* Deliberately run the newer worker first at every boundary. */
    pace_expect(&vm,result,2000000000,3000000000,0,false);
    pace_expect(&peer,result,2000000000,3000000000,50,false);
    pace_expect(&later,result,2000000000,3000000000,50,false);
    pace_expect(&later,result,2050000000,3000000000,1,false);
    Value *legacy_args[]={value_data(V_STR,(const uint8_t *)"fifo",4),value_size(50)};
    Value *legacy=vm_crawl_pacing_call(&vm,legacy_args,result);
    size_t legacy_wait=0;
    assert(legacy && value_index(legacy->as.named.values[0],&legacy_wait) && legacy_wait==1);
    release(legacy); release(legacy_args[0]); release(legacy_args[1]);
    pace_expect(&peer,result,2050000000,3000000000,0,false);
    pace_expect(&peer,result,2050000000,3000000000,50,false);
    pace_expect(&peer,result,2100000000,3000000000,1,false);
    pace_expect(&later,result,2100000000,3000000000,0,false);
    /* Cancelled head consumes no future slot; the address can be reused. */
    vm_crawl_pacing_forget(&peer);
    pace_expect(&vm,result,2100000000,3000000000,50,false);
    pace_expect(&peer,result,2100000000,3000000000,50,false);
    pace_expect(&peer,result,2150000000,3000000000,1,false);
    pace_expect(&vm,result,2150000000,3000000000,0,false);
    vm_crawl_pacing_forget(&peer);
    /* Admission exactly at the deadline fails and leaves no phantom slot. */
    pace_expect(&peer,result,2150000000,2200000000,0,true);
    pace_expect(&later,result,2200000000,3000000000,0,false);
    /* A head that expires without another call is removed by its successor. */
    pace_expect(&peer,result,2200000000,2275000000,50,false);
    pace_expect(&vm,result,2200000000,3000000000,50,false);
    pace_expect(&vm,result,2275000000,3000000000,0,false);
    /* Explicit abandonment (handled error) and a fresh attempt by the same VM. */
    pace_expect(&peer,result,2275000000,3000000000,50,false);
    pace_expect(&peer,result,2275000000,2200000000,0,true);
    pace_expect(&vm,result,2325000000,3000000000,0,false);
    pace_expect(&peer,result,2325000000,3000000000,50,false);
    pace_expect(&peer,result,2374999999,3000000000,1,false);
    pace_expect(&peer,result,2375000000,3000000000,0,false);
    for(size_t fail=1;;fail++) {
        VM admission={.crawl_pacing=vm_crawl_pacing_create()};
        assert(admission.crawl_pacing);
        pace_expect(&admission,result,4000000000,5000000000,0,false);
        pace_expect(&admission,result,4000000000,5000000000,50,false);
        PnBigInt end={0}; assert(pn_big_from_u64(&end,5000000000));
        Value *a[]={value_data(V_STR,(const uint8_t *)"fifo",4),value_size(50),value_big(V_INSTANT,&end)};
        pn_big_free(&end);
        fault_reset(fail); fault_monotonic_time(4050000000);
        Value *out=vm_crawl_pacing_until(&admission,a,result);
        bool failed=fault_triggered();
        assert(failed ? !out : out!=NULL);
        release(out);
        fault_reset(0);
        /* An allocation failure must not advance the site's timestamp. */
        pace_expect(&admission,result,4050000000,5000000000,failed?0:50,false);
        for(size_t i=0;i<3;i++) release(a[i]);
        vm_crawl_pacing_forget(&admission);
        vm_crawl_pacing_destroy(admission.crawl_pacing);
        if(!failed) break;
    }
    release(args[0]); release(args[1]);
    vm_crawl_pacing_destroy(vm.crawl_pacing);
    vm_schema_handle_release(result); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    fault_reset(0);
    assert(!fault_live());
    puts("crawl pacing exact clock boundaries: ok");
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "worker-scope")) {
        scoped_owner_sweeps();
        assert(fault_live() == 0);
        puts("scoped owner allocation failures: ok");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "task-lifecycle")) {
        operand = value_size(42);
        assert(operand);
        for (task_finish_mode = 0; task_finish_mode < 4; task_finish_mode++) {
            sweep("task lifecycle", task_lifetimes);
            sweep("async typed lifecycle", async_lifetimes);
        }
        sweep("reusable task lifecycle", reusable_task_lifetimes);
        release(operand);
        assert(fault_live() == 0);
        puts("task lifecycle allocation failures: ok");
        return 0;
    }

    if (argc == 2 && !strcmp(argv[1], "failure-capture")) {
        operand = value_size(42);
        assert(operand);
        sweep("failure capture completion", resumable_frames);
        resumable_stop = true;
        sweep("failure capture cancellation", resumable_frames);
        resumable_stop = false;
        resumable_trap = true;
        sweep("failure capture trap", resumable_frames);
        release(operand);
        for (typed_nested_fault_mode = 10; typed_nested_fault_mode < 18; typed_nested_fault_mode++)
            sweep("failure capture nested artifact", typed_nested_allocations);
        assert(fault_live() == 0);
        puts("native failure capture allocation faults: ok");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "host-process")) {
        host_failures();
        assert(!fault_live() && !fault_descriptors() && !fault_children());
        puts("host process/group/clock fault contracts: ok");
        return 0;
    }
    if (argc == 1 || (argc == 2 && !strcmp(argv[1], "crawl-pacing"))) {
        crawl_pacing_clock_contracts();
        if (argc == 2) return 0;
    }
    if (argc == 1 || (argc == 2 && !strcmp(argv[1], "constructors"))) {
        named_storage_allocation_boundaries();
        const size_t counts[] = {0, 1, 8, 9, 16};
        for (size_t mode = 0; mode < 8; mode++) {
            constructor_typed = (mode & 1) != 0;
            constructor_variant = (mode & 2) != 0;
            constructor_underflow = (mode & 4) != 0;
            for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); i++) {
                constructor_count = counts[i];
                if (constructor_underflow && !constructor_count) {
                    continue;
                }
                sweep("constructor operand ownership", constructor_operand_allocations);
            }
        }
        assert(fault_live() == 0);
        if (argc == 2) {
            puts("constructor operand allocation failures: ok");
            return 0;
        }
    }
    if (argc == 3 && (!strcmp(argv[1], "typed-collection-artifact") ||
        !strcmp(argv[1], "typed-tcp-artifact") || !strcmp(argv[1], "typed-async-artifact") || !strcmp(argv[1], "typed-artifact") ||
        !strcmp(argv[1], "typed-native-artifact") || !strcmp(argv[1], "typed-worker-artifact") || !strcmp(argv[1], "typed-scoped-artifact"))) {
        typed_scoped_artifact = !strcmp(argv[1], "typed-scoped-artifact");
        typed_native_artifact = !strcmp(argv[1], "typed-native-artifact");
        typed_async_artifact = !strcmp(argv[1], "typed-async-artifact");
        typed_tcp_artifact = !strcmp(argv[1], "typed-tcp-artifact");
        fault_reset(0);
        FILE *file = fopen(argv[2], "rb"); assert(file);
        assert(!fseek(file, 0, SEEK_END)); long length = ftell(file); assert(length > 0 && length < MAX_ARTIFACT);
        rewind(file); typed_artifact_length = (size_t)length;
        typed_artifact = malloc(typed_artifact_length); assert(typed_artifact);
        assert(fread(typed_artifact, 1, typed_artifact_length, file) == typed_artifact_length); fclose(file);
        if (!strcmp(argv[1], "typed-worker-artifact")) { typed_worker_allocations(false); typed_worker_allocations(true); }
        else sweep("typed saved execution", typed_execution_allocations);
        if (!strcmp(argv[1], "typed-collection-artifact")) typed_collection_cancellation();
        free(typed_artifact); assert(!fault_live());
        puts("typed saved execution allocation failures: ok");
        return 0;
    }
    if (argc == 1 || (argc == 2 && !strcmp(argv[1], "schemas"))) {
        schema_decode_preflight();
        schema_shared_calls_preflight();
        schema_root_sharing_preflight();
        schema_shallow_preflight();
        schema_scalar_preflight();
        schema_empty_array_preflight();
        schema_leaf_sharing_preflight(SCHEMA_NOMINAL);
        schema_leaf_sharing_preflight(SCHEMA_CORE);
        for (variant_bad_section = 0; variant_bad_section < 4; variant_bad_section++)
            sweep("variant decoding and malformed rollback", variant_decode_allocations);
        variant_bad_section = 0;
        schema_call_preflight();
        schema_maximum_call_failures();
        sweep("schema ownership", schema_allocations);
        sweep("schema final-binder ownership and generic call", schema_binder_capacity_allocations);
        sweep("schema collections", schema_collection_allocations);
        sweep("schema call environments", schema_call_allocations);
        sweep("schema decoding", schema_decode_allocations);
        schema_decode_contracts = true;
        sweep("schema and function decoding", schema_decode_allocations);
        schema_decode_bad_schema = true;
        sweep("schema and function malformed rollback", schema_decode_allocations);
        schema_decode_bad_schema = false;
        schema_decode_bad_contract = true;
        sweep("malformed function contract rollback", schema_decode_allocations);
        schema_decode_bad_contract = false;
        schema_decode_contracts = schema_decode_bad_schema = false;
        if (argc == 2) { puts("schema allocation failures: ok"); return 0; }
    }
    sweep("worker source owner, admission and completion", worker_source_allocations);
    worker_source_send_allocations();
    worker_snapshot_service_allocations();
    sweep("typed endpoint allocation failures", endpoint_allocations);
    if (argc == 2 && !strcmp(argv[1], "worker-source")) {
        assert(fault_live() == 0);
        puts("worker source allocation failures: ok");
        return 0;
    }
    for(cpu_fault_mode=0;cpu_fault_mode<8;cpu_fault_mode++)sweep("typed CPU resource creation and mutation acknowledgement",typed_cpu_resource_allocations);
    typed_console_input_faults();
    for(console_process_fault_mode=0;console_process_fault_mode<3;console_process_fault_mode++)
        sweep("typed console/process checked completion",typed_console_process_allocations);
    for(filesystem_fault_mode=0;filesystem_fault_mode<6;filesystem_fault_mode++)
        sweep("typed filesystem temporary checked publication and cancellation",typed_filesystem_allocations);
    sweep("typed filesystem nested fresh result reconstruction",typed_filesystem_result_allocations);
    sweep("typed decimal guard metadata and allocation-free admission", typed_decimal_guard_allocations);
    sweep("typed arithmetic guard metadata and allocation-free admission", typed_arithmetic_guard_allocations);
    sweep("typed domain guards, base graphs, widening rollback and Rat snapshots", typed_domain_guard_allocations);
    typed_http_transport_complete=false;
    sweep("typed outbound HTTP stream atomic publication and suspended execution rollback",typed_http_transport_allocations);
    typed_http_transport_complete=true;
    sweep("typed outbound HTTP checked read completion allocation rollback",typed_http_transport_allocations);
    for(typed_http_cancel=0;typed_http_cancel<4;typed_http_cancel++)
        sweep("typed HTTP host construction, retained routes, request ownership and cancellation",typed_http_allocations);
    typed_tcp_ready_failure=false; sweep("typed TCP callback errors and native outcome construction", typed_tcp_allocations);
    typed_tcp_ready_failure=true; sweep("typed TCP readiness failure and native completion", typed_tcp_allocations);
    sweep("typed guard owner, construction, snapshots and State callbacks", typed_guard_allocations);
    sweep("typed State creation, wait, retry and callback rollback", typed_state_allocations);
    sweep("typed closure creation, environment, conversion and invocation", typed_closure_allocations);
    sweep("typed callable construction, conversion and indirect execution", typed_callable_allocations);
    sweep("local-effect inference", effect_inference_allocations);
    depth_allocation_contracts();
    if (argc == 2 && !strcmp(argv[1], "value-depth")) {
        puts("value-depth allocation failures: ok");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "cpu-resources")) {
        cpu_resource_faults();
        assert(fault_live() == 0);
        puts("digest/gzip allocation failures: ok");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "process-io")) {
        process_async_faults();
        puts("process allocation failures: ok");
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "filesystem-io")) {
        root_read_faults(); puts("filesystem ownership faults: ok"); return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "console-io")) {
        console_write_faults();
        console_read_faults();
        puts("console allocation failures: ok");
        return 0;
    }
    Value *state_items[80];
    for (size_t i = 0; i < 80; i++) state_items[i] = value_size(i);
    state_fixture = value_sequence(V_ARRAY, state_items, 80);
    for (size_t i = 0; i < 80; i++) release(state_items[i]);
    StateStatus state_status;
    state_cell_fixture = state_create(value_unit(), &state_status);
    assert(state_fixture && state_cell_fixture && state_status == STATE_OK);
    sweep("State creation admission and ownership", state_creation_allocations);
    sweep("State commit failure and reservation rollback", state_commit_allocations);
    function_reference_fixture = value_data(V_STR, (const uint8_t *)"target", 6);
    sweep("tagged function reference", function_reference_allocations);
    release(function_reference_fixture);
    for (state_execution_mode = 0; state_execution_mode < 4; state_execution_mode++)
        sweep("State execution commit, suspension and cancellation", state_execution_allocations);
    release(state_cell_fixture);
    release(state_fixture);
    if (argc == 2 && !strcmp(argv[1], "state-cells")) {
        printf("State allocation failures: %zu checked\n", sweeps);
        return 0;
    }

    /* Boolean construction/ownership must not attempt an allocation. */
    fault_reset(1);
    Value *shared_yes = value_bool(true), *shared_no = value_bool(false);
    assert(shared_yes && shared_no && shared_yes->as.boolean && !shared_no->as.boolean);
    release(retain(shared_yes));
    release(retain(shared_no));
    release(shared_yes);
    release(shared_no);
    assert(fault_attempts() == 0 && !fault_triggered() && fault_live() == 0);
    fault_reset(1);
    Value *shared_unit = value_unit(), *shared_void = value_void();
    assert(shared_unit && shared_void && shared_unit != shared_void);
    assert(shared_unit->kind == V_UNIT && shared_void->kind == V_VOID);
    release(retain(shared_unit));
    release(retain(shared_void));
    release(shared_unit);
    release(shared_void);
    assert(fault_attempts() == 0 && !fault_triggered() && fault_live() == 0);
    fault_reset(0);
    sweep("empty array literal", empty_array_allocations);
    for (literal_tag = 0; literal_tag <= 3; literal_tag++) {
        for (literal_budget = 1; literal_budget <= 2; literal_budget++) {
            sweep("literal cache ownership", literal_cache_allocations);
        }
    }
    for (size_t mode = 0; mode < 4; mode++) {
        argument_indirect = (mode & 1) != 0;
        argument_underflow = (mode & 2) != 0;
        for (argument_count = 8; argument_count <= 9; argument_count++) {
            sweep("inline/heap call argument ownership", call_argument_allocations);
        }
    }
    Value *index_items[64];
    for (size_t i = 0; i < 64; i++) {
        index_items[i] = value_size(i);
        assert(index_items[i]);
    }
    index_fixture = value_sequence(V_SET, index_items, 64);
    assert(index_fixture);
    sweep("optional collection index", collection_index_allocations);
    release(index_fixture);
    for (size_t i = 0; i < 64; i++) {
        assert(index_items[i]->refs == 1);
        release(index_items[i]);
    }
    Value *capture_items[80];
    for (size_t i = 0; i < 80; i++) { capture_items[i] = value_size(i); assert(capture_items[i]); }
    closure_fixture = value_sequence(V_ARRAY, capture_items, 80);
    assert(closure_fixture);
    sweep("closure environment and graph walk ownership", construct_closure);
    construction_arguments[0] = value_data(V_STR, (const uint8_t *)"body", 4);
    construction_arguments[1] = closure_fixture;
    construction_arguments[2] = value_size(1);
    assert(construction_arguments[0] && construction_arguments[2]);
    sweep("checked closure construction", construct_checked_closure);
    release(construction_arguments[0]);
    release(construction_arguments[2]);
    release(closure_fixture);
    for (size_t count = 8; count <= 9; count++) {
        CaptureCheck status;
        invocation_fixture = value_closure("target", capture_items, count, &status);
        assert(invocation_fixture && status == CAPTURE_ALLOWED);
        sweep("closure invocation frame and argument ownership", invoke_closure);
        host_invocation = true;
        sweep("host closure invocation ownership", invoke_closure);
        host_invocation = false;
        release(invocation_fixture);
    }
    for (size_t i = 0; i < 80; i++) { assert(capture_items[i]->refs == 1); release(capture_items[i]); }
    if (argc == 2 && !strcmp(argv[1], "closures")) {
        assert(fault_live() == 0);
        puts("closure allocation failures: ok");
        return 0;
    }
    indexed_frame_reuse();
    sweep("indexed locals preparation and frame ownership", indexed_locals_allocations);
    concatenation_faults();
    if (argc == 2 && !strcmp(argv[1], "concat")) {
        assert(fault_live() == 0);
        puts("concatenation allocation failures: ok");
        return 0;
    }
    root_read_faults();
    for (typed_nested_fault_mode = 0; typed_nested_fault_mode < 18; typed_nested_fault_mode++)
        sweep("typed nested child decode, execution and owner cleanup", typed_nested_allocations);
    compiler_helpers_io_allocations();
    for (compiler_helpers_fault_mode = 0; compiler_helpers_fault_mode < 4; compiler_helpers_fault_mode++)
        sweep("typed compiler helper print completion and terminal exit", typed_compiler_helpers_allocations);
    for(void_fault_mode=0;void_fault_mode<6;void_fault_mode++)sweep("typed Void completion, generic async frames and retained callables",typed_void_allocations);
    for(invocation_fault_mode=0;invocation_fault_mode<10;invocation_fault_mode++)sweep("typed invocation timers, environment, arguments and clock errors",typed_invocation_allocations);
    /* The root-read suite tests the cleanup service's first startup failure. */
    typed_staging_lost_acknowledgement();
    for(staging_fault_mode=0;staging_fault_mode<4;staging_fault_mode++)sweep("typed staging create publication and cancellation",typed_staging_allocations);
    console_write_faults();
    console_read_faults();
    process_async_faults();
    if (argc == 3) {
        check_artifact(argv[1], argv[2]);
        return 0;
    }
    typed_async_allocations(false);
    typed_async_allocations(true);
    sweep("TCP request and completion", tcp_allocations);
    cpu_resource_faults();
    sweep("HTTP transport ownership", http_allocations);
    for (stream_fault_mode = 0; stream_fault_mode < 4; stream_fault_mode++)
        sweep("HTTP typed stream ownership", http_stream_allocations);
    fault_reset(0);
    http_values[0] = value_data(V_STR, (const uint8_t *)"127.0.0.1", 9);
    http_values[1] = value_size(8080);
    http_values[2] = value_size(42);
    http_values[3] = value_data(V_STR, (const uint8_t *)"GET", 3);
    http_values[4] = value_data(V_STR, (const uint8_t *)"/", 1);
    http_values[5] = value_data(V_STR, (const uint8_t *)"handler", 7);
    for (size_t i = 0; i < 6; i++) assert(http_values[i]);
    sweep("routed HTTP state and writer ownership", routed_state_allocations);
    for (size_t i = 0; i < 6; i++) { assert(http_values[i]->refs == 1); release(http_values[i]); }

    for (server_cancel = 0; server_cancel < 3; server_cancel++) {
        server_streaming = false;
        sweep("TCP server ownership", server_allocations);
        server_streaming = true;
        sweep("TCP streaming server ownership", server_allocations);
    }
    server_cancel = 0;
    const char *server_failures[] = {"socket", "bind", "listen", "accept",
                                     "poll",   "recv", "send",   "clock_gettime"};
    for (size_t i = 0; i < sizeof(server_failures) / sizeof(*server_failures); i++) {
        fault_reset(0);
        server_syscall = server_failures[i];
        server_streaming = false;
        server_allocations();
        assert(fault_live() == 0 && fault_descriptors() == 0);
        fault_reset(0);
        server_streaming = true;
        server_allocations();
        assert(fault_live() == 0 && fault_descriptors() == 0);
    }
    server_syscall = NULL;
    server_streaming = false;
    fault_reset(0);
    sweep("decode", decode_program);
    sweep("coverage collection", coverage_allocations);
    sweep("coverage session", coverage_session_allocations);
    operand = value_size(42);
    assert(operand);
    sweep("record", construct_record);
    sweep("array", construct_array);
    append_failures();
    sweep("text", construct_text);
    sweep("frames", frames);
    sweep("resumable completion", resumable_frames);
    resumable_stop = true;
    sweep("resumable suspended destruction", resumable_frames);
    resumable_stop = false;
    resumable_trap = true;
    sweep("resumable trap", resumable_frames);
    for (task_finish_mode = 0; task_finish_mode < 4; task_finish_mode++) {
        sweep("task lifecycle", task_lifetimes);
        sweep("async typed lifecycle", async_lifetimes);
    }
    sweep("reusable task lifecycle", reusable_task_lifetimes);
    scoped_owner_sweeps();
    release(operand);

    left = integer("999999999999999999999999999");
    right = integer("123456789");
    for (operation = 0; operation <= 4; operation++) {
        sweep("integer arithmetic", arithmetic);
    }
    release(left);
    release(right);
    left = decimal("12345", -3);
    right = decimal("25", -2);
    for (operation = 0; operation <= 10; operation++) {
        sweep("decimal arithmetic", arithmetic);
    }
    release(left);
    release(right);
    format_arguments[1] = value_size(2);
    format_arguments[2] = value_size(0);
    format_arguments[0] = decimal("9995", -3);
    sweep("decimal formatting carry", decimal_formatting);
    release(format_arguments[0]);
    format_arguments[0] = decimal("12345", 3);
    sweep("decimal formatting padding", decimal_formatting);
    release(format_arguments[0]);
    Value *numerator = value_size(1), *denominator = value_size(3);
    const char *format_error = NULL;
    format_arguments[0] = value_rat(&numerator->as.integer, &denominator->as.integer, &format_error);
    assert(format_arguments[0] && !format_error);
    sweep("rational formatting", decimal_formatting);
    release(numerator);
    release(denominator);
    for (size_t i = 0; i < 3; i++) release(format_arguments[i]);
    host_failures();
    filesystem_failures();
    nested_failures();
    assert(fault_live() == 0);
    printf("native fault contracts: %zu allocation failures checked\n", sweeps);
    return 0;
}
