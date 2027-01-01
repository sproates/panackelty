#ifdef NDEBUG
#undef NDEBUG
#endif
#include "schema.h"
#include "typed_native.h"
#include "program.h"
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "schema_bytes.h"
#include "snapshot.h"
#include "render.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  char box_name[8];
  VMSchemaRecord records[2];
  VMSchemaType types[5];
  VMSchemaField fields[2];
  uint32_t arguments[2], binders[2];
  VMSchemaInput input;
} Fixture;

static void fixture(Fixture *f) {
  memset(f, 0, sizeof(*f));
  strcpy(f->box_name, "Box");
  f->records[0] = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "main.panack",
                                   f->box_name,       0,  0,  1, false};
  f->records[1] = (VMSchemaRecord){
      SCHEMA_STANDALONE, "", "", "main.panack", "Node", 1, 1, 1, false};
  f->types[0] = (VMSchemaType){SCHEMA_PARAMETER, 0, 0, 0, 0};
  f->types[1] = (VMSchemaType){SCHEMA_PARAMETER, 0, 1, 0, 0};
  f->types[2] = (VMSchemaType){SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 1};
  f->types[3] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  f->types[4] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1};
  f->fields[0] = (VMSchemaField){"value", 0};
  f->fields[1] = (VMSchemaField){"next", 2};
  f->arguments[0] = 1;
  f->arguments[1] = 3;
  f->binders[0] = f->binders[1] = 1;
  f->input = (VMSchemaInput){f->records, 2, f->types,   5, f->arguments, 2,
                             f->fields,  2, f->binders, 2};
}
static void rejected(VMSchemaBudget *budget, const VMSchemaInput *input,
                     VMSchemaStatus expected) {
  size_t before = vm_schema_budget_used(budget);
  VMSchemaStatus status = SCHEMA_OK;
  assert(!vm_schema_owner_create(budget, input, &status));
  assert(status == expected && vm_schema_budget_used(budget) == before);
}
static void lifetime_and_budget(void) {
  Fixture f;
  fixture(&f);
  VMSchemaStatus status;
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &f.input, &status);
  assert(owner && status == SCHEMA_OK);
  size_t charge = vm_schema_owner_charge(owner);
  assert(charge > sizeof(f.types) + sizeof(f.records) &&
         vm_schema_budget_used(budget) == charge);
  VMSchemaOwner *second = vm_schema_owner_create(budget, &f.input, &status);
  assert(second && second != owner &&
         vm_schema_budget_used(budget) == charge * 2);
  vm_schema_owner_release(second);
  assert(vm_schema_budget_used(budget) == charge);
  assert(vm_schema_owner_retain(owner));
  Program program = {.schema_owner = owner};
  memset(&f, 0, sizeof(f)); /* All input storage can disappear immediately. */
  free_program(&program);
  assert(!program.schema_owner && vm_schema_budget_used(budget) == charge);
  assert(!strcmp(vm_schema_record(owner, 0)->name, "Box"));
  assert(!strcmp(vm_schema_field(owner, 0)->name, "value"));
  assert(vm_schema_type(owner, 2)->target == 1);
  uint32_t argument;
  assert(vm_schema_argument(owner, 0, &argument) && argument == 1);
  assert(!vm_schema_argument(owner, 2, &argument));
  assert(!vm_schema_argument(owner, 0, NULL));
  assert(!vm_schema_record(owner, 2) && !vm_schema_field(owner, 2) &&
         !vm_schema_type(owner, 5));
  vm_schema_budget_close(budget);
  fixture(&f);
  rejected(budget, &f.input, SCHEMA_CLOSED);
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);

  budget = vm_schema_budget_create(charge - 1);
  assert(budget);
  rejected(budget, &f.input, SCHEMA_LIMIT);
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge);
  assert(budget);
  owner = vm_schema_owner_create(budget, &f.input, &status);
  assert(owner && vm_schema_budget_used(budget) == charge);
  assert(vm_schema_owner_retain(owner));
  program.schema_owner = owner;
  free_program(&program);
  rejected(budget, &f.input, SCHEMA_LIMIT); /* Retired owner blocks reload. */
  vm_schema_owner_release(owner);
  owner = vm_schema_owner_create(budget, &f.input, &status);
  assert(owner);
  vm_schema_budget_close(budget);
  vm_schema_budget_release(
      budget); /* Host teardown before last schema alias. */
  assert(!strcmp(vm_schema_record(owner, 1)->name, "Node"));
  vm_schema_owner_release(owner);
}
static void invalid_tables(void) {
  Fixture f;
  fixture(&f);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  rejected(budget, NULL, SCHEMA_INVALID);
  f.input.types = NULL;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.input.type_count = SIZE_MAX;
  rejected(budget, &f.input, SCHEMA_LIMIT);
  fixture(&f);
  f.records[1].name = "Box";
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.records[1].binder = 0;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.records[0].package_name = "forged";
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.records[0].package = SCHEMA_MANIFEST;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.records[0].module = "\xff";
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.records[0].field_start = UINT32_MAX;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.fields[1].type = 0; /* Foreign binder hidden inside a field. */
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.arguments[1] = 0; /* Box[parameter from binder 0] in binder 1's field. */
  f.fields[1].type = 4;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.binders[0] = 2;
  f.types[4].argument_start = 0;
  f.types[4].argument_count = 2;
  f.arguments[1] = 0; /* Application combines binder 1 and binder 0. */
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.fields[0].type = f.fields[1].type =
      3; /* Closed Str fields: no scope error. */
  f.records[0].field_count = 2;
  f.records[1].field_count = 0;
  VMSchemaStatus status;
  VMSchemaOwner *valid = vm_schema_owner_create(budget, &f.input, &status);
  assert(valid && status == SCHEMA_OK);
  vm_schema_owner_release(valid);
  f.fields[1].name = f.fields[0].name; /* Change only the name. */
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.fields[0].type = 99;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.types[0].target = 1;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.types[0].binder = 99;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.types[3].target = UINT32_MAX;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.types[3].binder = 0;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.types[2].argument_count = 0;
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.arguments[0] = 2; /* Expression cycle, not declaration recursion. */
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.arguments[0] = 4; /* Forward reference. */
  rejected(budget, &f.input, SCHEMA_INVALID);
  fixture(&f);
  f.binders[0] = VM_SCHEMA_MAX_ARITY + 1;
  rejected(budget, &f.input, SCHEMA_LIMIT);
  vm_schema_budget_release(budget);
}
static void depth_and_names(void) {
  uint32_t arity = 1, arguments[VM_SCHEMA_MAX_DEPTH];
  VMSchemaType types[VM_SCHEMA_MAX_DEPTH + 1];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  for (size_t i = 1; i <= VM_SCHEMA_MAX_DEPTH; i++) {
    arguments[i - 1] = (uint32_t)(i - 1);
    types[i] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED,
                              (uint32_t)(i - 1), 1};
  }
  VMSchemaRecord record = {SCHEMA_MANIFEST, "package", "1", "main.panack",
                           "Box",           0,         0,   0, false};
  VMSchemaInput input = {&record,   1,
                         types,     VM_SCHEMA_MAX_DEPTH,
                         arguments, VM_SCHEMA_MAX_DEPTH - 1,
                         NULL,      0,
                         &arity,    1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaStatus status;
  assert(budget);
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
  assert(owner && status == SCHEMA_OK);
  vm_schema_owner_release(owner);
  input.type_count++;
  input.argument_count++;
  rejected(budget, &input, SCHEMA_LIMIT);
  input.type_count--;
  input.argument_count--;
  char name[VM_SCHEMA_MAX_NAME + 2];
  memset(name, 'a', sizeof(name));
  name[sizeof(name) - 1] = 0;
  record.name = name;
  rejected(budget, &input, SCHEMA_LIMIT);
  name[VM_SCHEMA_MAX_NAME] = 0;
  owner = vm_schema_owner_create(budget, &input, &status);
  assert(owner);
  vm_schema_owner_release(owner);
  vm_schema_budget_release(budget);
}
static void closed_handles(void) {
  Fixture f;
  fixture(&f);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaStatus status;
  assert(budget);
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &f.input, &status);
  VMSchemaOwner *foreign = vm_schema_owner_create(budget, &f.input, &status);
  assert(owner && foreign);
  size_t before = vm_schema_budget_used(budget);
  VMSchemaHandle *text = NULL, *box = NULL, *again = NULL, *other = NULL;
  assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &text) ==
         SCHEMA_OK);
  assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &box) ==
         SCHEMA_OK);
  assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &again) ==
         SCHEMA_OK);
  assert(box == again && vm_schema_handle_owner(box) == owner);
  assert(vm_schema_handle_kind(box) == SCHEMA_NOMINAL &&
         vm_schema_handle_target(box) == 0);
  assert(vm_schema_handle_arity(box) == 1 &&
         !vm_schema_handle_argument(box, 1));
  bool equal;
  assert(vm_schema_handle_equal(box, again, &equal) == SCHEMA_OK && equal);
  assert(vm_schema_handle_equal(text, vm_schema_handle_argument(box, 0),
                                &equal) == SCHEMA_OK &&
         equal);
  assert(vm_schema_handle_equal(text, box, &equal) == SCHEMA_OK && !equal);
  assert(vm_schema_resolve(foreign, 3, VM_SCHEMA_CLOSED, NULL, 0, &other) ==
         SCHEMA_OK);
  assert(vm_schema_handle_equal(text, other, &equal) == SCHEMA_OK && !equal);
  VMSchemaHandle *result = NULL;
  size_t used = vm_schema_budget_used(budget);
  assert(vm_schema_resolve(owner, 0, 0, &other, 1, &result) == SCHEMA_INVALID &&
         !result);
  assert(vm_schema_resolve(owner, 0, 1, &text, 1, &result) == SCHEMA_INVALID &&
         !result);
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &result) ==
             SCHEMA_INVALID &&
         !result);
  assert(vm_schema_budget_used(budget) == used);
  assert(vm_schema_resolve(owner, 0, 0, &text, 1, &result) == SCHEMA_OK &&
         result == text);
  vm_schema_handle_release(result);
  /* Substitute a closed nested argument; the resulting graph retains it. */
  assert(vm_schema_resolve(owner, 2, 1, &box, 1, &result) == SCHEMA_OK);
  assert(vm_schema_handle_target(result) == 1 &&
         vm_schema_handle_argument(result, 0) == box);
  vm_schema_handle_release(box);
  vm_schema_handle_release(again);
  vm_schema_handle_release(other);
  vm_schema_handle_release(text);
  vm_schema_owner_release(foreign);
  Program program = {.schema_owner = owner};
  free_program(&program);
  assert(!strcmp(vm_schema_record(vm_schema_handle_owner(result), 1)->name,
                 "Node"));
  vm_schema_budget_close(budget);
  VMSchemaHandle *rejected = NULL;
  assert(vm_schema_resolve(vm_schema_handle_owner(result), 3, VM_SCHEMA_CLOSED,
                           NULL, 0, &rejected) == SCHEMA_CLOSED);
  vm_schema_handle_release(result);
  assert(before > 0 && !vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
}
static void instantiation_depth_and_budget(void) {
  Fixture f;
  fixture(&f);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &f.input, &status);
  assert(budget && owner);
  size_t owner_charge = vm_schema_owner_charge(owner);
  VMSchemaHandle *handle = NULL, *next = NULL;
  assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &handle) ==
         SCHEMA_OK);
  size_t scalar_charge = vm_schema_budget_used(budget) - owner_charge;
  for (size_t depth = 1; depth < VM_SCHEMA_MAX_DEPTH; depth++) {
    assert(vm_schema_resolve(owner, 2, 1, &handle, 1, &next) == SCHEMA_OK);
    vm_schema_handle_release(handle);
    handle = next;
  }
  size_t used = vm_schema_budget_used(budget);
  assert(vm_schema_resolve(owner, 2, 1, &handle, 1, &next) == SCHEMA_LIMIT &&
         !next);
  assert(vm_schema_budget_used(budget) == used);
  vm_schema_handle_release(handle);
  assert(vm_schema_budget_used(budget) == owner_charge);
  vm_schema_owner_release(owner);
  vm_schema_budget_release(budget);

  budget = vm_schema_budget_create(owner_charge + scalar_charge);
  owner = vm_schema_owner_create(budget, &f.input, &status);
  assert(owner);
  /* A scalar fits exactly, but the enclosing Box fails after partial work. */
  assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &handle) ==
             SCHEMA_LIMIT &&
         !handle);
  assert(vm_schema_budget_used(budget) == owner_charge);
  assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &handle) ==
         SCHEMA_OK);
  vm_schema_owner_release(owner);
  vm_schema_budget_release(budget);
  assert(vm_schema_handle_target(handle) == SCHEMA_STR);
  vm_schema_handle_release(handle);
}

static void phantom_identity_and_comparison_work(void) {
  uint32_t arity = 1, arguments[] = {0, 1};
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "main.panack",
                           "Catalogue",       0,  0,  1, false};
  VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                          {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
                          {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
                          {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1},
                          {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1}};
  VMSchemaField field = {"name", 2};
  VMSchemaInput input = {&record, 1,      types, 5,      arguments,
                         2,       &field, 1,     &arity, 1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
  VMSchemaHandle *nat = NULL, *integer = NULL;
  assert(owner && vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0,
                                    &nat) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &integer) ==
         SCHEMA_OK);
  bool equal;
  assert(vm_schema_handle_equal(nat, integer, &equal) == SCHEMA_OK && !equal);
  vm_schema_handle_release(nat);
  vm_schema_handle_release(integer);
  vm_schema_owner_release(owner);

  /* Many distinct but equivalent Array<Str> leaves exercise the comparison work
   * cap independently of depth and queue-size bounds. Core Str leaves alone
   * now share handles and would no longer require these comparisons. */
  enum { LEAVES = 512, GROUPS = 8, WIDTH = 64, ROOT = LEAVES + GROUPS + 1 };
  VMSchemaType wide_types[ROOT + 2];
  uint32_t wide_arguments[LEAVES + WIDTH + 1];
  arity = WIDTH;
  record.field_count = 0;
  wide_types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  wide_arguments[0] = 0;
  for (size_t i = 0; i < LEAVES; i++) {
    wide_types[i + 1] =
        (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1};
    wide_arguments[i + 1] = (uint32_t)i + 1;
  }
  for (size_t i = 0; i < GROUPS; i++)
    wide_types[LEAVES + i + 1] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED,
                                            (uint32_t)(i * WIDTH + 1), WIDTH};
  for (size_t i = 0; i < WIDTH; i++)
    wide_arguments[LEAVES + i + 1] = (uint32_t)(LEAVES + i % GROUPS + 1);
  wide_types[ROOT] =
      (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, LEAVES + 1, WIDTH};
  /* Distinct root expressions preserve independent comparison graphs. */
  wide_types[ROOT + 1] = wide_types[ROOT];
  input = (VMSchemaInput){
      &record,        1,    wide_types, ROOT + 2, wide_arguments,
      LEAVES + WIDTH + 1, NULL, 0,          &arity,   1};
  owner = vm_schema_owner_create(budget, &input, &status);
  assert(owner);
  assert(vm_schema_resolve(owner, ROOT, VM_SCHEMA_CLOSED, NULL, 0, &nat) ==
         SCHEMA_OK);
  assert(vm_schema_resolve(owner, ROOT + 1, VM_SCHEMA_CLOSED, NULL, 0, &integer) ==
         SCHEMA_OK);
  assert(vm_schema_handle_equal(nat, integer, &equal) == SCHEMA_LIMIT &&
         !equal);
  assert(vm_schema_handle_equal(nat, nat, &equal) == SCHEMA_OK && equal);
  vm_schema_handle_release(nat);
  vm_schema_handle_release(integer);
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
}

static void wire_rejected(VMSchemaBudget *budget, const uint8_t *bytes, size_t length,
                          VMSchemaStatus expected) {
  size_t before = vm_schema_budget_used(budget);
  VMSchemaOwner *out = (VMSchemaOwner *)budget; /* Failure must clear a non-NULL slot. */
  assert(decode_schema(bytes, length, budget, &out) == expected && !out);
  assert(vm_schema_budget_used(budget) == before);
}

static void wire_u32(uint8_t *bytes, size_t *at, uint32_t value) {
  bytes[(*at)++] = (uint8_t)(value >> 24);
  bytes[(*at)++] = (uint8_t)(value >> 16);
  bytes[(*at)++] = (uint8_t)(value >> 8);
  bytes[(*at)++] = (uint8_t)value;
}

static void binder_capacity(void)
{
    size_t count = VM_SCHEMA_MAX_BINDERS;
    uint32_t *binders = calloc(count + 1, sizeof(*binders));
    VMSchemaFunction *contracts = calloc(count, sizeof(*contracts));
    assert(binders && contracts);
    binders[count - 1] = 1;
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, (uint32_t)(count - 1), 0, 0}};
    VMSchemaInput input = {.types = types, .type_count = 2, .binders = binders, .binder_count = count};
    for (size_t i = 0; i < count; i++) {
        contracts[i] = (VMSchemaFunction){(uint32_t)i, (uint32_t)i, 0, 0,
            i == count - 1 ? 1u : 0u, SCHEMA_PURE};
    }
    VMSchemaFunctions functions = {contracts, count, NULL, 0};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    assert(owner && status == SCHEMA_OK);
    size_t charge = vm_schema_owner_charge(owner);
    uint32_t arity = 0;
    assert(vm_schema_binder(owner, count - 1, &arity) && arity == 1);
    assert(!vm_schema_binder(owner, count, &arity));
    VMSchemaHandle *natural = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &natural) == SCHEMA_OK);
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(owner, (uint32_t)(count - 1), &natural, 1, &call) == SCHEMA_OK);
    assert(vm_schema_call_result(call) == natural);
    vm_schema_call_release(call); vm_schema_handle_release(natural);
    assert(vm_schema_budget_used(budget) == charge);
    input.binder_count++;
    assert(!vm_schema_owner_create_with_functions(budget, &input, &functions, &status) && status == SCHEMA_LIMIT);
    assert(vm_schema_budget_used(budget) == charge);
    input.binder_count--;
    contracts[count - 1].binder = (uint32_t)count;
    assert(!vm_schema_owner_create_with_functions(budget, &input, &functions, &status) && status == SCHEMA_INVALID);
    contracts[count - 1].binder = (uint32_t)(count - 1);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
    for (size_t limit = charge - 1; limit <= charge; limit++) {
        budget = vm_schema_budget_create(limit); assert(budget);
        owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
        assert((owner != NULL) == (limit == charge));
        assert(status == (limit == charge ? SCHEMA_OK : SCHEMA_LIMIT));
        vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    }
    /* Decode the same last binder, including a generic function result. */
    uint8_t *bytes = calloc(54 + (count + 1) * 4, 1);
    assert(bytes);
    size_t at = 0;
    wire_u32(bytes, &at, 0); wire_u32(bytes, &at, 2); wire_u32(bytes, &at, 0);
    wire_u32(bytes, &at, 0); wire_u32(bytes, &at, (uint32_t)count);
    bytes[at++] = SCHEMA_CORE; wire_u32(bytes, &at, SCHEMA_NAT); wire_u32(bytes, &at, VM_SCHEMA_CLOSED);
    wire_u32(bytes, &at, 0); wire_u32(bytes, &at, 0);
    bytes[at++] = SCHEMA_PARAMETER; wire_u32(bytes, &at, 0); wire_u32(bytes, &at, (uint32_t)(count - 1));
    wire_u32(bytes, &at, 0); wire_u32(bytes, &at, 0);
    for (size_t i = 0; i < count; i++) wire_u32(bytes, &at, binders[i]);
    uint8_t function_bytes[29] = {0}; size_t position = 0;
    wire_u32(function_bytes, &position, 1); wire_u32(function_bytes, &position, 0);
    wire_u32(function_bytes, &position, 0); wire_u32(function_bytes, &position, (uint32_t)(count - 1));
    wire_u32(function_bytes, &position, 0); wire_u32(function_bytes, &position, 0);
    wire_u32(function_bytes, &position, 1); function_bytes[position++] = SCHEMA_PURE;
    assert(position == sizeof(function_bytes));
    budget = vm_schema_budget_create(SIZE_MAX); assert(budget); owner = NULL;
    assert(decode_schema_with_functions(bytes, at, function_bytes, position, budget, &owner) == SCHEMA_OK);
    assert(vm_schema_function(owner, 0)->binder == count - 1);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget));
    size_t header = 16; wire_u32(bytes, &header, (uint32_t)(count + 1));
    owner = NULL;
    assert(decode_schema_with_functions(bytes, at + 4, function_bytes, position, budget, &owner) == SCHEMA_LIMIT && !owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    free(bytes); free(contracts); free(binders);
}

static void schema_section_boundaries(void) {
  uint8_t *bytes = calloc(MAX_SCHEMA_SECTION, 1);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(bytes && budget);
  /* Unreferenced field entries are legal metadata. This isolates aggregate text
   * limits from declaration identities, field arities and binder scopes. */
  const struct { uint32_t fields; size_t name; VMSchemaStatus status; } cases[] = {
    {1, 1024, SCHEMA_OK}, {1, 1025, SCHEMA_LIMIT},
    {64, 1023, SCHEMA_OK}, {64, 1024, SCHEMA_LIMIT}
  };
  for (size_t c = 0; c < sizeof(cases) / sizeof(*cases); c++) {
    size_t at = 0;
    wire_u32(bytes, &at, 0);
    wire_u32(bytes, &at, 1);
    wire_u32(bytes, &at, 0);
    wire_u32(bytes, &at, cases[c].fields);
    wire_u32(bytes, &at, 0);
    bytes[at++] = SCHEMA_CORE;
    wire_u32(bytes, &at, SCHEMA_STR);
    wire_u32(bytes, &at, VM_SCHEMA_CLOSED);
    wire_u32(bytes, &at, 0);
    wire_u32(bytes, &at, 0);
    for (size_t i = 0; i < cases[c].fields; i++) {
      bytes[at++] = (uint8_t)(cases[c].name >> 8);
      bytes[at++] = (uint8_t)cases[c].name;
      memset(bytes + at, 'x', cases[c].name);
      at += cases[c].name;
      wire_u32(bytes, &at, 0);
    }
    VMSchemaOwner *owner = NULL;
    assert(decode_schema(bytes, at, budget, &owner) == cases[c].status);
    if (cases[c].status == SCHEMA_OK) {
      assert(strlen(vm_schema_field(owner, cases[c].fields - 1)->name) == cases[c].name);
      vm_schema_owner_release(owner);
    } else assert(!owner);
    assert(!vm_schema_budget_used(budget));
  }
  memset(bytes, 0, MAX_SCHEMA_SECTION);
  VMSchemaOwner *owner = NULL;
  assert(decode_schema(bytes, 20, budget, &owner) == SCHEMA_OK);
  assert(owner && !vm_schema_record(owner, 0) && !vm_schema_type(owner, 0));
  vm_schema_owner_release(owner);
  wire_rejected(budget, bytes, MAX_SCHEMA_SECTION, SCHEMA_INVALID); /* Trailing bytes. */
  vm_schema_budget_release(budget);
  free(bytes);
}

static void schema_decoding(void) {
  assert(sizeof(schema_bytes) == 118);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  uint8_t bytes[sizeof(schema_bytes) + 1];
  memcpy(bytes, schema_bytes, sizeof(schema_bytes));
  VMSchemaOwner *owner = NULL;
  assert(decode_schema(bytes, sizeof(schema_bytes), budget, &owner) == SCHEMA_OK);
  size_t charge = vm_schema_owner_charge(owner);
  memset(bytes, 0, sizeof(bytes));
  assert(!strcmp(vm_schema_record(owner, 0)->module, "main"));
  assert(!strcmp(vm_schema_record(owner, 0)->name, "Box"));
  assert(!strcmp(vm_schema_field(owner, 0)->name, "value"));
  VMSchemaHandle *handle = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
  assert(vm_schema_handle_target(vm_schema_handle_argument(handle, 0)) == SCHEMA_STR);
  vm_schema_handle_release(handle);
  /* Every prefix rejects while an unrelated retained owner remains charged. */
  for (size_t n = 0; n < sizeof(schema_bytes); n++)
    wire_rejected(budget, schema_bytes, n, SCHEMA_INVALID);
  memcpy(bytes, schema_bytes, sizeof(schema_bytes));
  bytes[sizeof(schema_bytes)] = 0;
  wire_rejected(budget, bytes, sizeof(bytes), SCHEMA_INVALID);
  wire_rejected(budget, NULL, 0, SCHEMA_INVALID);
  wire_rejected(budget, schema_bytes, MAX_SCHEMA_SECTION + 1u, SCHEMA_LIMIT);
  assert(decode_schema(schema_bytes, sizeof(schema_bytes), budget, NULL) == SCHEMA_INVALID);
  VMSchemaOwner *out = owner;
  assert(decode_schema(schema_bytes, sizeof(schema_bytes), NULL, &out) == SCHEMA_INVALID && !out);
  /* Each independent table count rejects before allocation or multiplication. */
  for (size_t count = 0; count < 5; count++) {
    memcpy(bytes, schema_bytes, sizeof(schema_bytes));
    memset(bytes + count * 4, 255, 4);
    wire_rejected(budget, bytes, sizeof(schema_bytes), SCHEMA_LIMIT);
  }
  const struct { size_t offset; uint8_t value; VMSchemaStatus status; } mutations[] = {
    {20, 255, SCHEMA_INVALID}, /* Unknown package. */
    {48, 255, SCHEMA_INVALID}, /* Unknown type kind. */
    {33, 0, SCHEMA_INVALID}, {33, 0xff, SCHEMA_INVALID}, /* NUL / malformed UTF-8. */
    {34, 0, SCHEMA_INVALID}, /* Nonempty prefix must not hide an embedded NUL. */
    {105, 0, SCHEMA_INVALID}, {105, 0xc0, SCHEMA_INVALID},
    {107, 0, SCHEMA_INVALID},
    {31, 5, SCHEMA_LIMIT}, /* Name length > 1024. */
    {39, 1, SCHEMA_INVALID}, /* Record refers to absent binder. */
    {56, 1, SCHEMA_INVALID}, /* Parameter refers to absent binder. */
    {69, 255, SCHEMA_INVALID}, /* Unknown core type. */
    {86, 1, SCHEMA_INVALID}, /* Missing nominal declaration. */
    {98, 0, SCHEMA_INVALID}, /* Wrong application arity. */
    {102, 2, SCHEMA_INVALID}, /* Application refers to itself. */
    {113, 3, SCHEMA_INVALID}, /* Field refers to missing type. */
    {117, 65, SCHEMA_LIMIT} /* Generic arity above bound. */
  };
  for (size_t i = 0; i < sizeof(mutations) / sizeof(*mutations); i++) {
    memcpy(bytes, schema_bytes, sizeof(schema_bytes));
    bytes[mutations[i].offset] = mutations[i].value;
    wire_rejected(budget, bytes, sizeof(schema_bytes), mutations[i].status);
  }
  memcpy(bytes, schema_bytes, sizeof(schema_bytes));
  bytes[33] = 0xc3; bytes[34] = 0xa9; /* Valid multibyte UTF-8, same byte length. */
  assert(decode_schema(bytes, sizeof(schema_bytes), budget, &out) == SCHEMA_OK);
  assert(!strcmp(vm_schema_record(out, 0)->name, "\xc3\xa9x"));
  vm_schema_owner_release(out);
  /* Mutation smoke: accepted changes must still clean up; rejected changes must
   * leave neither an output nor new charges. Covers every encoded byte. */
  for (size_t i = 0; i < sizeof(schema_bytes); i++) {
    for (size_t bit = 0; bit < 8; bit++) {
      memcpy(bytes, schema_bytes, sizeof(schema_bytes));
      bytes[i] ^= (uint8_t)(1u << bit);
      out = NULL;
      VMSchemaStatus status = decode_schema(bytes, sizeof(schema_bytes), budget, &out);
      assert((status == SCHEMA_OK) == (out != NULL));
      vm_schema_owner_release(out);
      assert(vm_schema_budget_used(budget) == charge);
    }
  }
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge - 1);
  assert(budget);
  wire_rejected(budget, schema_bytes, sizeof(schema_bytes), SCHEMA_LIMIT);
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge);
  assert(budget);
  assert(decode_schema(schema_bytes, sizeof(schema_bytes), budget, &owner) == SCHEMA_OK);
  Program program = {.schema_owner = owner};
  assert(vm_schema_owner_retain(owner));
  free_program(&program);
  wire_rejected(budget, schema_bytes, sizeof(schema_bytes), SCHEMA_LIMIT);
  vm_schema_owner_release(owner);
  assert(decode_schema(schema_bytes, sizeof(schema_bytes), budget, &owner) == SCHEMA_OK);
  vm_schema_budget_close(budget);
  wire_rejected(budget, schema_bytes, sizeof(schema_bytes), SCHEMA_CLOSED);
  vm_schema_budget_release(budget);
  assert(!strcmp(vm_schema_record(owner, 0)->name, "Box"));
  vm_schema_owner_release(owner);
}

static void schema_artifact_boundary(void) {
  /* Empty typed tables remain decodable, including without an entry point. */
  uint8_t artifact[66] = {
    'P','A','N','A','C','K','B','C',0, 0,10, 0,0,
    [16] = 20, [40] = 8, [52] = 12
  };
  Program program;
  const char *error = NULL;
  assert(decode(artifact, 65, &program, &error) && program.schema_owner);
  free_program(&program);
  assert(!decode(artifact, sizeof(artifact), &program, &error));
  assert(!strcmp(error, "trailing data"));
  free_program(&program);
  artifact[10] = 11;
  assert(decode(artifact, 65, &program, &error) && program.schema_owner);
  free_program(&program);
  for (unsigned version = 9; version <= 12; version += 3) {
    artifact[10] = (uint8_t)version;
    assert(!decode(artifact, sizeof(artifact), &program, &error));
    assert(!strcmp(error, "unsupported bytecode version") && !program.schema_owner);
  }
}

static void schema_name_decoding(void) {
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  /* A valid long name makes the input-length-sized arena shorter than the name
   * in many truncated prefixes. Those are malformed input, not text exhaustion. */
  uint8_t long_name[sizeof(schema_bytes) - 3 + 300];
  memcpy(long_name, schema_bytes, 31);
  long_name[31] = 1; long_name[32] = 44;
  memset(long_name + 33, 'x', 300);
  memcpy(long_name + 333, schema_bytes + 36, sizeof(schema_bytes) - 36);
  VMSchemaOwner *owner = NULL;
  assert(decode_schema(long_name, sizeof(long_name), budget, &owner) == SCHEMA_OK);
  assert(strlen(vm_schema_record(owner, 0)->name) == 300);
  vm_schema_owner_release(owner);
  for (size_t n = 0; n < sizeof(long_name); n++)
    wire_rejected(budget, long_name, n, SCHEMA_INVALID);

  /* Literal, distinct package identity fields catch field swaps. */
  uint8_t manifest[sizeof(schema_bytes) + 8];
  const uint8_t identity[] = {1, 0,3,'p','k','g', 0,5,'1','.','2','.','3'};
  memcpy(manifest, schema_bytes, 20);
  memcpy(manifest + 20, identity, sizeof(identity));
  memcpy(manifest + 20 + sizeof(identity), schema_bytes + 25, sizeof(schema_bytes) - 25);
  assert(decode_schema(manifest, sizeof(manifest), budget, &owner) == SCHEMA_OK);
  memset(manifest, 0, sizeof(manifest));
  const VMSchemaRecord *record = vm_schema_record(owner, 0);
  assert(record->package == SCHEMA_MANIFEST);
  assert(!strcmp(record->package_name, "pkg") && !strcmp(record->package_version, "1.2.3"));
  assert(!strcmp(record->module, "main") && !strcmp(record->name, "Box"));
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
}

typedef struct {
  VMSchemaRecord record;
  VMSchemaField field;
  VMSchemaType types[5];
  uint32_t arguments[2], binders[3], parameters[65];
  VMSchemaFunction functions[2];
  VMSchemaInput input;
  VMSchemaFunctions contracts;
} FunctionFixture;

static void function_fixture(FunctionFixture *f) {
  memset(f, 0, sizeof(*f));
  f->record = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "main", "Box", 0, 0, 1, false};
  f->field = (VMSchemaField){"value", 0};
  f->types[0] = (VMSchemaType){SCHEMA_PARAMETER, 0, 0, 0, 0};
  f->types[1] = (VMSchemaType){SCHEMA_PARAMETER, 0, 1, 0, 0};
  f->types[2] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  f->types[3] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1};
  f->types[4] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1};
  f->arguments[0] = 1; f->arguments[1] = 2;
  f->binders[0] = 1; f->binders[1] = 1;
  for (size_t i = 0; i < 65; i++) f->parameters[i] = 3;
  f->parameters[1] = 4;
  f->functions[0] = (VMSchemaFunction){0, 1, 0, 1, 3, SCHEMA_PURE};
  f->functions[1] = (VMSchemaFunction){1, 2, 1, 1, 2, SCHEMA_ASYNC};
  f->input = (VMSchemaInput){&f->record, 1, f->types, 5, f->arguments, 2,
                            &f->field, 1, f->binders, 3};
  f->contracts = (VMSchemaFunctions){f->functions, 2, f->parameters, 2};
}

static void function_rejected(VMSchemaBudget *budget, FunctionFixture *f,
                               VMSchemaStatus expected) {
  size_t before = vm_schema_budget_used(budget);
  VMSchemaStatus status;
  assert(!vm_schema_owner_create_with_functions(budget, &f->input, &f->contracts, &status));
  assert(status == expected && vm_schema_budget_used(budget) == before);
}

static void function_metadata(void) {
  FunctionFixture f;
  function_fixture(&f);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(owner && status == SCHEMA_OK);
  size_t charge = vm_schema_owner_charge(owner);
  memset(f.functions, 0, sizeof(f.functions));
  memset(f.parameters, 0, sizeof(f.parameters));
  const VMSchemaFunction *contract = vm_schema_function(owner, 0);
  assert(contract && contract->function == 0 && contract->binder == 1 &&
         contract->parameter_count == 1 && contract->result == 3 && contract->effect == SCHEMA_PURE);
  assert(vm_schema_function(owner, 1)->effect == SCHEMA_ASYNC);
  assert(!vm_schema_function(owner, 2) && !vm_schema_function(NULL, 0));
  uint32_t parameter;
  assert(vm_schema_parameter(owner, 0, &parameter) && parameter == 3);
  assert(vm_schema_parameter(owner, 1, &parameter) && parameter == 4);
  assert(!vm_schema_parameter(owner, 2, &parameter) && !vm_schema_parameter(owner, 0, NULL));
  assert(!vm_schema_parameter(NULL, 0, &parameter));
  VMSchemaHandle *text = NULL, *result = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, contract->result, contract->binder, &text, 1, &result) == SCHEMA_OK);
  assert(vm_schema_handle_argument(result, 0) == text);
  vm_schema_handle_release(text);
  vm_schema_handle_release(result);

  Function functions[] = {{.name = "first", .pure = true, .param_count = 1},
                          {.name = "second", .is_async = true, .param_count = 1}};
  Program program = {.count = 2, .functions = functions, .schema_owner = owner};
  const char *error = NULL;
  assert(verify_schema_functions(&program, &error));
  for (size_t i = 0; i < 2; i++) {
    functions[i].param_count++;
    assert(!verify_schema_functions(&program, &error));
    functions[i].param_count--;
    functions[i].pure = !functions[i].pure;
    assert(!verify_schema_functions(&program, &error));
    functions[i].pure = !functions[i].pure;
    functions[i].is_async = !functions[i].is_async;
    assert(!verify_schema_functions(&program, &error));
    functions[i].is_async = !functions[i].is_async;
  }
  program.count = 1;
  assert(!verify_schema_functions(&program, &error));
  program.count = VM_SCHEMA_MAX_FUNCTIONS + 1u;
  assert(!verify_schema_functions(&program, &error));
  program.count = 2;
  program.functions = NULL;
  assert(!verify_schema_functions(&program, &error));
  program.functions = functions;
  program.verified_function_order = program.resolved_calls = program.resolved_locals =
    program.resolved_constants = true;
  program.constant_count = 10;
  functions[0].local_effect = functions[1].local_effect = true;
  functions[1].param_count++;
  assert(!verify(&program, &error) && !strcmp(error, "schema function signature mismatch"));
  assert(!program.verified_function_order && !program.resolved_calls && !program.resolved_locals &&
         !program.resolved_constants && !program.constant_count);
  assert(!functions[0].local_effect && !functions[1].local_effect);
  functions[1].param_count--;
  program.verified_function_order = program.resolved_calls = program.resolved_locals =
    program.resolved_constants = true;
  program.constant_count = 10;
  functions[0].local_effect = functions[1].local_effect = true;
  assert(!verify(&program, &error) && !strcmp(error, "typed artifact execution is not implemented"));
  assert(!program.verified_function_order && !program.resolved_calls && !program.resolved_locals &&
         !program.resolved_constants && !program.constant_count);
  assert(!functions[0].local_effect && !functions[1].local_effect);
  program.schema_owner = NULL;
  assert(verify_schema_functions(&program, &error));

  function_fixture(&f);
  f.functions[0].effect = SCHEMA_IMPURE;
  VMSchemaOwner *impure = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(impure && status == SCHEMA_OK);
  functions[0].pure = false;
  program.schema_owner = impure;
  assert(verify_schema_functions(&program, &error));
  vm_schema_owner_release(impure);
  function_fixture(&f);
  f.functions[1].function = 2;
  VMSchemaOwner *sparse = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(sparse && status == SCHEMA_OK);
  Function sparse_functions[] = {
    {.name = "first", .pure = true, .param_count = 1},
    {.name = "gap", .param_count = 0},
    {.name = "second", .is_async = true, .param_count = 1}
  };
  Program sparse_program = {.count = 3, .functions = sparse_functions, .schema_owner = sparse};
  /* The unmatched slot deliberately differs: contract position is not the
   * executable index. Both the positive and negative checks use slot 2. */
  assert(verify_schema_functions(&sparse_program, &error));
  sparse_functions[2].param_count++;
  assert(!verify_schema_functions(&sparse_program, &error) &&
         !strcmp(error, "schema function signature mismatch"));
  vm_schema_owner_release(sparse);
  function_fixture(&f);
  f.functions[0].parameter_count = 64;
  f.functions[1].parameter_start = 64;
  f.parameters[64] = 4;
  f.contracts.parameter_count = 65;
  f.functions[1].function = VM_SCHEMA_MAX_FUNCTIONS - 1;
  VMSchemaOwner *boundary = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(boundary && status == SCHEMA_OK);
  assert(vm_schema_function(boundary, 0)->parameter_count == 64);
  assert(vm_schema_function(boundary, 1)->function == VM_SCHEMA_MAX_FUNCTIONS - 1);
  vm_schema_owner_release(boundary);

  /* Reject malformed tables independently, retaining the existing owner. */
  function_fixture(&f); f.contracts.functions = NULL;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.contracts.parameters = NULL;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.contracts.function_count = VM_SCHEMA_MAX_FUNCTIONS + 1u;
  function_rejected(budget, &f, SCHEMA_LIMIT);
  function_fixture(&f); f.contracts.parameter_count = VM_SCHEMA_MAX_PARAMETERS + 1u;
  function_rejected(budget, &f, SCHEMA_LIMIT);
  /* The last entry keeps ordering valid, isolating the executable index bound. */
  function_fixture(&f); f.functions[1].function = VM_SCHEMA_MAX_FUNCTIONS;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].effect = (VMSchemaEffect)99;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].effect = (VMSchemaEffect)-1;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].result = 5;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.parameters[0] = 5;
  function_rejected(budget, &f, SCHEMA_INVALID);
  /* A closed signature isolates the binder bound from parameter scope checks. */
  function_fixture(&f); f.functions[1].binder = 3;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].parameter_start = UINT32_MAX;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].parameter_count = UINT32_MAX;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].parameter_count = 65; f.contracts.parameter_count = 65;
  function_rejected(budget, &f, SCHEMA_LIMIT);
  function_fixture(&f); f.functions[1].function = 0;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].function = 2;
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[1].binder = 1; /* Otherwise closed signature. */
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[1].binder = 0; /* Record binder collision. */
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[0].result = 0; /* Foreign parameter in result. */
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.parameters[0] = 0; /* Foreign parameter in input. */
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.functions[1].result = 3; /* Foreign nested parameter. */
  function_rejected(budget, &f, SCHEMA_INVALID);
  function_fixture(&f); f.parameters[1] = 3;
  function_rejected(budget, &f, SCHEMA_INVALID);
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);

  function_fixture(&f);
  budget = vm_schema_budget_create(charge - 1);
  assert(budget);
  function_rejected(budget, &f, SCHEMA_LIMIT);
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge);
  assert(budget);
  owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(owner && status == SCHEMA_OK && vm_schema_budget_used(budget) == charge);
  assert(vm_schema_owner_retain(owner));
  Program owned = {.schema_owner = owner};
  free_program(&owned);
  function_rejected(budget, &f, SCHEMA_LIMIT);
  vm_schema_budget_close(budget);
  function_rejected(budget, &f, SCHEMA_CLOSED);
  vm_schema_budget_release(budget);
  assert(vm_schema_function(owner, 1)->result == 2);
  vm_schema_owner_release(owner);
}

static void function_wire_rejected(VMSchemaBudget *budget, const uint8_t *schema,
    size_t length, const uint8_t *functions, size_t function_length, VMSchemaStatus expected) {
  size_t before = vm_schema_budget_used(budget);
  VMSchemaOwner *owner = (VMSchemaOwner *)budget;
  assert(decode_schema_with_functions(schema, length, functions, function_length, budget,
                                     &owner) == expected);
  assert(!owner && vm_schema_budget_used(budget) == before);
}

static void function_section_decoding(void) {
  uint8_t schema[SCHEMA_FUNCTION_FIXTURE_SIZE], functions[sizeof(schema_function_bytes) + 1];
  schema_function_fixture(schema);
  memcpy(functions, schema_function_bytes, sizeof(schema_function_bytes));
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaOwner *owner = NULL;
  assert(decode_schema_with_functions(schema, sizeof(schema), functions,
      sizeof(schema_function_bytes), budget, &owner) == SCHEMA_OK);
  size_t charge = vm_schema_owner_charge(owner);
  memset(schema, 0, sizeof(schema)); memset(functions, 0, sizeof(functions));
  const VMSchemaFunction *contract = vm_schema_function(owner, 0);
  assert(contract && contract->function == 7 && contract->binder == 1 &&
         contract->parameter_start == 0 && contract->parameter_count == 2 &&
         contract->result == 4 && contract->effect == SCHEMA_ASYNC);
  uint32_t type;
  assert(vm_schema_parameter(owner, 0, &type) && type == 3);
  assert(vm_schema_parameter(owner, 1, &type) && type == 2);
  VMSchemaHandle *text = NULL, *parameter = NULL;
  assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 3, contract->binder, &text, 1, &parameter) == SCHEMA_OK);
  assert(parameter == text);
  vm_schema_handle_release(parameter); vm_schema_handle_release(text);
  Function executable[8] = {0};
  executable[7] = (Function){.name = "typed", .is_async = true, .param_count = 2};
  Program program = {.count = 8, .functions = executable, .schema_owner = owner};
  const char *error = NULL;
  assert(verify_schema_functions(&program, &error));
  assert(!verify(&program, &error) && !strcmp(error, "typed artifact execution is not implemented"));

  schema_function_fixture(schema);
  for (size_t n = 0; n < sizeof(schema_function_bytes); n++)
    function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes, n, SCHEMA_INVALID);
  for (size_t n = 0; n < sizeof(schema); n++)
    function_wire_rejected(budget, schema, n, schema_function_bytes,
                           sizeof(schema_function_bytes), SCHEMA_INVALID);
  memcpy(functions, schema_function_bytes, sizeof(schema_function_bytes));
  functions[sizeof(schema_function_bytes)] = 0;
  function_wire_rejected(budget, schema, sizeof(schema), functions, sizeof(functions), SCHEMA_INVALID);
  function_wire_rejected(budget, schema, sizeof(schema), NULL, 0, SCHEMA_INVALID);
  function_wire_rejected(budget, NULL, 0, schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_INVALID);
  function_wire_rejected(budget, schema, MAX_SCHEMA_SECTION + 1u, schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_LIMIT);
  function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes,
                         MAX_SCHEMA_FUNCTION_SECTION + 1u, SCHEMA_LIMIT);
  assert(decode_schema_with_functions(schema, sizeof(schema), schema_function_bytes,
      sizeof(schema_function_bytes), budget, NULL) == SCHEMA_INVALID);
  VMSchemaOwner *out = owner;
  assert(decode_schema_with_functions(schema, sizeof(schema), schema_function_bytes,
      sizeof(schema_function_bytes), NULL, &out) == SCHEMA_INVALID && !out);
  for (size_t count = 0; count < 2; count++) {
    memcpy(functions, schema_function_bytes, sizeof(schema_function_bytes));
    memset(functions + count * 4, 255, 4);
    function_wire_rejected(budget, schema, sizeof(schema), functions,
                           sizeof(schema_function_bytes), SCHEMA_LIMIT);
  }
  const struct { size_t offset; uint8_t value; } mutations[] = {
    {10, 16}, /* Executable index beyond bound. */
    {15, 0}, {15, 2}, /* Declaration binder collision / absent binder. */
    {19, 1}, {23, 3}, /* Invalid parameter slice. */
    {27, 5}, {27, 0}, /* Absent result / foreign scoped result. */
    {28, 3}, /* Unknown effect. */
    {32, 0}, {36, 5} /* Foreign parameter / absent type expression. */
  };
  for (size_t i = 0; i < sizeof(mutations) / sizeof(*mutations); i++) {
    memcpy(functions, schema_function_bytes, sizeof(schema_function_bytes));
    functions[mutations[i].offset] = mutations[i].value;
    function_wire_rejected(budget, schema, sizeof(schema), functions,
                           sizeof(schema_function_bytes), SCHEMA_INVALID);
  }
  /* Matching wire counts are insufficient: schema-side scope changes reject. */
  schema[107] = 0; /* Generic expression now belongs to the record binder. */
  function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_INVALID);
  schema_function_fixture(schema);
  uint8_t empty[8] = {0};
  assert(decode_schema_with_functions(schema, sizeof(schema), empty, sizeof(empty),
                                     budget, &out) == SCHEMA_OK);
  assert(!vm_schema_function(out, 0));
  vm_schema_owner_release(out);
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge - 1);
  assert(budget);
  function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_LIMIT);
  vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge);
  assert(budget);
  assert(decode_schema_with_functions(schema, sizeof(schema), schema_function_bytes,
      sizeof(schema_function_bytes), budget, &owner) == SCHEMA_OK);
  assert(vm_schema_owner_retain(owner));
  Program owned = {.schema_owner = owner};
  free_program(&owned);
  function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_LIMIT);
  vm_schema_budget_close(budget);
  function_wire_rejected(budget, schema, sizeof(schema), schema_function_bytes,
                         sizeof(schema_function_bytes), SCHEMA_CLOSED);
  vm_schema_budget_release(budget);
  assert(vm_schema_function(owner, 0)->function == 7);
  vm_schema_owner_release(owner);
}

static void multiple_function_sections(void) {
  uint8_t schema[SCHEMA_FUNCTION_FIXTURE_SIZE + 4];
  schema_function_fixture(schema);
  schema[19] = 3; /* Separate zero-arity binder for the second function. */
  memset(schema + SCHEMA_FUNCTION_FIXTURE_SIZE, 0, 4);
  uint8_t contracts[] = {
    0,0,0,2, 0,0,0,3,
    /* Generic impure function 7: (T, Box[Str]) -> Nat. */
    0,0,0,7, 0,0,0,1, 0,0,0,0, 0,0,0,2, 0,0,0,4, 0,
    /* Pure function 257: (Nat) -> Str, with a nonzero parameter start. */
    0,0,1,1, 0,0,0,2, 0,0,0,2, 0,0,0,1, 0,0,0,1, 1,
    0,0,0,3, 0,0,0,2, 0,0,0,4
  };
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaOwner *owner = NULL;
  assert(decode_schema_with_functions(schema, sizeof(schema), contracts, sizeof(contracts),
      budget, &owner) == SCHEMA_OK);
  memset(schema, 0, sizeof(schema)); memset(contracts, 0, sizeof(contracts));
  const VMSchemaFunction *first = vm_schema_function(owner, 0);
  const VMSchemaFunction *second = vm_schema_function(owner, 1);
  assert(first && first->function == 7 && first->binder == 1 && first->parameter_start == 0 &&
         first->parameter_count == 2 && first->result == 4 && first->effect == SCHEMA_IMPURE);
  assert(second && second->function == 257 && second->binder == 2 && second->parameter_start == 2 &&
         second->parameter_count == 1 && second->result == 1 && second->effect == SCHEMA_PURE);
  assert(!vm_schema_function(owner, 2));
  uint32_t type;
  assert(vm_schema_parameter(owner, 0, &type) && type == 3);
  assert(vm_schema_parameter(owner, 1, &type) && type == 2);
  assert(vm_schema_parameter(owner, 2, &type) && type == 4);
  Function *functions = calloc(258, sizeof(*functions));
  assert(functions);
  functions[7].param_count = 2;
  functions[257].param_count = 1;
  functions[257].pure = true;
  Program program = {.count = 258, .functions = functions, .schema_owner = owner};
  const char *error = NULL;
  assert(verify_schema_functions(&program, &error));
  functions[7].is_async = true;
  assert(!verify_schema_functions(&program, &error));
  functions[7].is_async = false;
  functions[257].pure = false;
  assert(!verify_schema_functions(&program, &error));
  free_program(&program);
  assert(!vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
}

static void call_rejected(VMSchemaOwner *owner, VMSchemaBudget *budget, uint32_t function,
    VMSchemaHandle *const *arguments, size_t count, VMSchemaStatus expected) {
  size_t before = vm_schema_budget_used(budget);
  VMSchemaCall *call = (VMSchemaCall *)budget;
  assert(vm_schema_call_create(owner, function, arguments, count, &call) == expected && !call);
  assert(vm_schema_budget_used(budget) == before);
}

static void call_environments(void) {
  FunctionFixture f;
  function_fixture(&f);
  f.functions[0].function = 7; f.functions[1].function = 257;
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  VMSchemaOwner *foreign = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(owner && foreign);
  VMSchemaHandle *text = NULL, *foreign_text = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  assert(vm_schema_resolve(foreign, 2, VM_SCHEMA_CLOSED, NULL, 0, &foreign_text) == SCHEMA_OK);

  /* ID 1 is in bounds but belongs to slot 0. Slot 1 has a different arity. */
  f.functions[0].function = 1;
  VMSchemaOwner *shifted = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(shifted && status == SCHEMA_OK);
  VMSchemaHandle *local = NULL;
  assert(vm_schema_resolve(shifted, 2, VM_SCHEMA_CLOSED, NULL, 0, &local) == SCHEMA_OK);
  VMSchemaCall *selected = NULL;
  assert(vm_schema_call_create(shifted, 1, &local, 1, &selected) == SCHEMA_OK);
  assert(vm_schema_call_function(selected) == vm_schema_function(shifted, 0));
  call_rejected(shifted, budget, 1, NULL, 0, SCHEMA_INVALID);
  vm_schema_call_release(selected);
  vm_schema_handle_release(local);
  vm_schema_owner_release(shifted);
  f.functions[0].function = 7;

  VMSchemaHandle *arguments[] = {text};
  VMSchemaCall *call = NULL, *plain = NULL;
  assert(vm_schema_call_create(owner, 7, arguments, 1, &call) == SCHEMA_OK);
  arguments[0] = NULL; /* The hidden environment owns its own references. */
  assert(vm_schema_call_function(call)->function == 7);
  assert(vm_schema_call_generic(call, 0) == text && !vm_schema_call_generic(call, 1));
  assert(vm_schema_handle_target(vm_schema_call_parameter(call, 0)) == 0);
  assert(!vm_schema_call_parameter(call, 1));
  bool equal;
  assert(vm_schema_handle_equal(vm_schema_call_parameter(call, 0), vm_schema_call_result(call),
                                 &equal) == SCHEMA_OK && equal);
  assert(vm_schema_call_create(owner, 257, NULL, 0, &plain) == SCHEMA_OK);
  assert(!vm_schema_call_generic(plain, 0));
  assert(vm_schema_handle_equal(vm_schema_call_parameter(call, 0), vm_schema_call_parameter(plain, 0),
                                 &equal) == SCHEMA_OK && equal);
  assert(vm_schema_handle_target(vm_schema_call_result(plain)) == SCHEMA_STR);
  VMSchemaHandle *resolved = NULL;
  assert(vm_schema_call_resolve(call, 1, &resolved) == SCHEMA_OK && resolved == text);
  vm_schema_handle_release(resolved);
  assert(vm_schema_call_resolve(call, 0, &resolved) == SCHEMA_INVALID && !resolved);
  assert(vm_schema_call_resolve(call, UINT32_MAX, &resolved) == SCHEMA_INVALID && !resolved);
  call_rejected(owner, budget, 0, &text, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, 8, &text, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, UINT32_MAX, &text, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, 7, NULL, 0, SCHEMA_INVALID);
  call_rejected(owner, budget, 7, NULL, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, 7, arguments, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, 7, &text, SIZE_MAX, SCHEMA_INVALID);
  call_rejected(owner, budget, 7, &foreign_text, 1, SCHEMA_INVALID);
  call_rejected(owner, budget, 257, &text, 1, SCHEMA_INVALID);
  assert(vm_schema_call_create(owner, 7, &text, 1, NULL) == SCHEMA_INVALID);
  call_rejected(NULL, budget, 7, &text, 1, SCHEMA_INVALID);
  assert(!vm_schema_call_retain(NULL) && !vm_schema_call_function(NULL));
  assert(!vm_schema_call_generic(NULL, 0) && !vm_schema_call_parameter(NULL, 0));
  assert(!vm_schema_call_result(NULL));
  assert(vm_schema_call_resolve(NULL, 0, &resolved) == SCHEMA_INVALID && !resolved);
  assert(vm_schema_call_resolve(call, 0, NULL) == SCHEMA_INVALID);
  vm_schema_call_release(NULL);
  /* Even an unused generic environment must be complete and from this owner.
   * Exercise the maximum generic arity and repeated retained handles. */
  function_fixture(&f);
  f.binders[1] = VM_SCHEMA_MAX_ARITY;
  f.functions[0].parameter_count = 0; f.functions[0].result = 2;
  VMSchemaOwner *unused = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(unused);
  VMSchemaHandle *unused_text = NULL;
  assert(vm_schema_resolve(unused, 2, VM_SCHEMA_CLOSED, NULL, 0, &unused_text) == SCHEMA_OK);
  VMSchemaHandle *many[VM_SCHEMA_MAX_ARITY];
  for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) many[i] = unused_text;
  VMSchemaCall *phantom = NULL;
  assert(vm_schema_call_create(unused, 0, many, VM_SCHEMA_MAX_ARITY, &phantom) == SCHEMA_OK);
  assert(vm_schema_call_generic(phantom, VM_SCHEMA_MAX_ARITY - 1) == unused_text);
  assert(!vm_schema_call_parameter(phantom, 0));
  call_rejected(unused, budget, 0, NULL, 0, SCHEMA_INVALID);
  many[VM_SCHEMA_MAX_ARITY - 1] = foreign_text;
  call_rejected(unused, budget, 0, many, VM_SCHEMA_MAX_ARITY, SCHEMA_INVALID);
  vm_schema_call_release(phantom);
  vm_schema_handle_release(unused_text); vm_schema_owner_release(unused);
  vm_schema_owner_release(foreign); vm_schema_handle_release(foreign_text);
  vm_schema_call_release(plain);
  assert(vm_schema_call_retain(call));
  vm_schema_call_release(call);
  VMSchemaHandle *escaped = vm_schema_call_result(call);
  assert(vm_schema_handle_retain(escaped));
  vm_schema_handle_release(text);
  arguments[0] = vm_schema_call_generic(call, 0);
  Program program = {.schema_owner = owner};
  free_program(&program);
  vm_schema_budget_close(budget);
  call_rejected(owner, budget, 7, arguments, 1, SCHEMA_CLOSED);
  assert(vm_schema_call_resolve(call, 2, &resolved) == SCHEMA_CLOSED && !resolved);
  vm_schema_budget_release(budget);
  assert(vm_schema_call_function(call)->function == 7);
  vm_schema_call_release(call);
  assert(vm_schema_handle_target(vm_schema_handle_argument(escaped, 0)) == SCHEMA_STR);
  vm_schema_handle_release(escaped);
}

static void call_environment_rollback(void) {
  FunctionFixture f;
  function_fixture(&f);
  f.contracts.function_count = 1;
  f.functions[0].parameter_count = 2;
  f.parameters[0] = 2; f.parameters[1] = 3; /* Str then Box[T]. */
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
  assert(owner);
  VMSchemaHandle *text = NULL, *deep = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  size_t initial = vm_schema_budget_used(budget);
  VMSchemaCall *call = NULL;
  assert(vm_schema_call_create(owner, 0, &text, 1, &call) == SCHEMA_OK);
  size_t complete = vm_schema_budget_used(budget);
  vm_schema_call_release(call);
  assert(vm_schema_budget_used(budget) == initial);
  assert(vm_schema_handle_retain(text)); deep = text;
  for (size_t i = 1; i < VM_SCHEMA_MAX_DEPTH; i++) {
    VMSchemaHandle *next = NULL;
    assert(vm_schema_resolve(owner, 3, 1, &deep, 1, &next) == SCHEMA_OK);
    vm_schema_handle_release(deep); deep = next;
  }
  /* The first parameter resolves before the nested second parameter hits depth. */
  call_rejected(owner, budget, 0, &deep, 1, SCHEMA_LIMIT);
  vm_schema_handle_release(deep);
  vm_schema_handle_release(text); vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  for (size_t shortfall = 0; shortfall < 2; shortfall++) {
    budget = vm_schema_budget_create(complete - shortfall);
    assert(budget);
    owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
    assert(owner);
    assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
    if (shortfall) call_rejected(owner, budget, 0, &text, 1, SCHEMA_LIMIT);
    else {
      assert(vm_schema_call_create(owner, 0, &text, 1, &call) == SCHEMA_OK);
      assert(vm_schema_budget_used(budget) == complete);
      vm_schema_call_release(call);
    }
    assert(vm_schema_budget_used(budget) == initial);
    vm_schema_handle_release(text); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  }
}

static void distinct_call_arguments_and_charge(void) {
  FunctionFixture f;
  function_fixture(&f);
  f.binders[1] = 2;
  f.types[4] = (VMSchemaType){SCHEMA_PARAMETER, 1, 1, 0, 0};
  f.contracts.function_count = 1;
  f.functions[0].parameter_count = 2; f.functions[0].result = 4;
  f.parameters[0] = 4; f.parameters[1] = 1; /* (U, T) -> U. */
  size_t initial = 0, complete = 0;
  for (size_t pass = 0; pass < 4; pass++) {
    size_t limit = pass == 0 ? SIZE_MAX : pass == 1 ? initial : pass == 2 ? complete - 1 : complete;
    VMSchemaBudget *budget = vm_schema_budget_create(limit);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &f.input, &f.contracts, &status);
    assert(owner);
    VMSchemaHandle *text = NULL, *box = NULL;
    assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
    VMSchemaHandle *arguments[] = {text, text};
    assert(vm_schema_resolve(owner, 3, 1, arguments, 2, &box) == SCHEMA_OK);
    arguments[1] = box;
    size_t before = vm_schema_budget_used(budget);
    if (pass == 0) initial = before;
    else assert(before == initial);
    if (pass == 1 || pass == 2) {
      call_rejected(owner, budget, 0, arguments, 2, SCHEMA_LIMIT);
      vm_schema_handle_release(text); vm_schema_handle_release(box);
      vm_schema_owner_release(owner);
    } else {
      VMSchemaCall *call = NULL;
      assert(vm_schema_call_create(owner, 0, arguments, 2, &call) == SCHEMA_OK);
      size_t used = vm_schema_budget_used(budget);
      /* No new parameter/result handles: this increase is the call's own charge. */
      assert(used > before);
      if (pass == 0) complete = used;
      else assert(used == complete);
      assert(vm_schema_call_generic(call, 0) == text);
      assert(vm_schema_call_generic(call, 1) == box);
      assert(vm_schema_call_parameter(call, 0) == box);
      assert(vm_schema_call_parameter(call, 1) == text);
      assert(vm_schema_call_result(call) == box);
      vm_schema_call_release(call);
      assert(vm_schema_budget_used(budget) == before);
      assert(vm_schema_call_create(owner, 0, arguments, 2, &call) == SCHEMA_OK);
      vm_schema_handle_release(text); vm_schema_handle_release(box);
      memset(arguments, 0, sizeof(arguments));
      vm_schema_owner_release(owner);
      assert(vm_schema_handle_kind(vm_schema_call_generic(call, 0)) == SCHEMA_CORE);
      assert(vm_schema_handle_kind(vm_schema_call_generic(call, 1)) == SCHEMA_NOMINAL);
      VMSchemaHandle *resolved = NULL;
      assert(vm_schema_call_resolve(call, 1, &resolved) == SCHEMA_OK);
      assert(resolved == vm_schema_call_generic(call, 0));
      vm_schema_handle_release(resolved);
      assert(vm_schema_call_resolve(call, 4, &resolved) == SCHEMA_OK);
      assert(resolved == vm_schema_call_generic(call, 1));
      vm_schema_handle_release(resolved);
      vm_schema_call_release(call);
    }
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  }
}

static void maximum_call_environment(void)
{
    uint32_t binders[] = {VM_SCHEMA_MAX_ARITY, 1};
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_PARAMETER, 0, 0, 0, 0},
                            {SCHEMA_PARAMETER, VM_SCHEMA_MAX_ARITY - 1, 0, 0, 0},
                            {SCHEMA_PARAMETER, 0, 1, 0, 0}};
    uint32_t parameters[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
        parameters[i] = i % 2 ? 3 : 2;
    }
    VMSchemaInput input = {.types = types, .type_count = 5, .binders = binders, .binder_count = 2};
    VMSchemaFunction function = {257, 0, 0, VM_SCHEMA_MAX_ARITY, 3, SCHEMA_PURE};
    VMSchemaFunctions functions = {&function, 1, parameters, VM_SCHEMA_MAX_ARITY};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    VMSchemaStatus status;
    assert(budget);
    VMSchemaOwner *owner =
        vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    VMSchemaOwner *foreign =
        vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    assert(owner && foreign);
    VMSchemaHandle *nat = NULL, *text = NULL, *other = NULL, *resolved = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
    assert(vm_schema_resolve(foreign, 0, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
    VMSchemaHandle *arguments[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
        arguments[i] = nat;
    }
    arguments[VM_SCHEMA_MAX_ARITY - 1] = NULL;
    call_rejected(owner, budget, 257, arguments, VM_SCHEMA_MAX_ARITY, SCHEMA_INVALID);
    assert(vm_schema_resolve(owner, 2, 0, arguments, VM_SCHEMA_MAX_ARITY, &resolved) ==
               SCHEMA_INVALID &&
           !resolved);
    arguments[VM_SCHEMA_MAX_ARITY - 1] = other;
    call_rejected(owner, budget, 257, arguments, VM_SCHEMA_MAX_ARITY, SCHEMA_INVALID);
    assert(vm_schema_resolve(owner, 2, 0, arguments, VM_SCHEMA_MAX_ARITY, &resolved) ==
               SCHEMA_INVALID &&
           !resolved);
    arguments[VM_SCHEMA_MAX_ARITY - 1] = text;
    call_rejected(owner, budget, 257, NULL, VM_SCHEMA_MAX_ARITY, SCHEMA_INVALID);
    call_rejected(owner, budget, 257, arguments, VM_SCHEMA_MAX_ARITY - 1, SCHEMA_INVALID);
    size_t before = vm_schema_budget_used(budget);
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(owner, 257, arguments, VM_SCHEMA_MAX_ARITY, &call) == SCHEMA_OK);
    for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
        assert(vm_schema_call_generic(call, i) == arguments[i]);
        assert(vm_schema_call_parameter(call, i) == (i % 2 ? text : nat));
    }
    assert(vm_schema_call_result(call) == text);
    assert(vm_schema_call_resolve(call, 3, &resolved) == SCHEMA_OK && resolved == text);
    vm_schema_handle_release(resolved);
    resolved = nat;
    assert(vm_schema_call_resolve(call, 4, &resolved) == SCHEMA_INVALID && !resolved);
    vm_schema_call_release(call);
    assert(vm_schema_budget_used(budget) == before);
    assert(vm_schema_call_create(owner, 257, arguments, VM_SCHEMA_MAX_ARITY, &call) == SCHEMA_OK);
    vm_schema_budget_close(budget);
    /* Shape/output validation precedes closed; binder and element validation follow it. */
    assert(vm_schema_resolve(owner, 5, 0, arguments, VM_SCHEMA_MAX_ARITY, &resolved) ==
               SCHEMA_INVALID &&
           !resolved);
    assert(vm_schema_resolve(owner, 0, 0, NULL, VM_SCHEMA_MAX_ARITY, &resolved) == SCHEMA_INVALID &&
           !resolved);
    assert(vm_schema_resolve(owner, 0, 99, NULL, 0, &resolved) == SCHEMA_CLOSED && !resolved);
    assert(vm_schema_resolve(owner, 0, 0, arguments, VM_SCHEMA_MAX_ARITY, NULL) == SCHEMA_INVALID);
    arguments[VM_SCHEMA_MAX_ARITY - 1] = NULL;
    call_rejected(owner, budget, 257, arguments, VM_SCHEMA_MAX_ARITY, SCHEMA_CLOSED);
    call_rejected(owner, budget, 257, NULL, VM_SCHEMA_MAX_ARITY, SCHEMA_INVALID);
    assert(vm_schema_call_resolve(call, 5, &resolved) == SCHEMA_INVALID && !resolved);
    assert(vm_schema_call_resolve(call, 4, &resolved) == SCHEMA_CLOSED && !resolved);
    assert(vm_schema_call_resolve(call, 3, &resolved) == SCHEMA_CLOSED && !resolved);
    vm_schema_call_release(call);
    assert(vm_schema_budget_used(budget) == before);
    vm_schema_handle_release(nat);
    vm_schema_handle_release(text);
    vm_schema_handle_release(other);
    vm_schema_owner_release(owner);
    vm_schema_owner_release(foreign);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void schema_frame_admission(void) {
  Instruction instructions[] = {
    {.op = OP_CONST, .constant = {.tag = 4, .boolean = true}}, {.op = OP_RETURN}
  };
  Function function = {.name = "main",
                       .ins = instructions, .ins_count = 2};
  Program program = {.count = 1, .functions = &function};
  const char *error = NULL;
  assert(verify(&program, &error));
  VM vm = {.program = &program};
  Value *value = execute(&vm, &function, NULL);
  assert(value && value->kind == V_BOOL && value->as.boolean && !vm.error);
  release(value);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaInput empty = {0};
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &empty, &status);
  assert(owner && status == SCHEMA_OK);
  VMCoverage *coverage = vm_coverage_create(&program, 2, UINT64_MAX);
  assert(coverage);
  const char *expected = "VM trap: typed artifact execution is not implemented";
  program.schema_owner = owner;
  assert(program.verified_function_order && !function.is_async);
  vm.coverage = coverage;
  assert(!execute(&vm, &function, NULL) && !strcmp(vm.error, expected) && !vm.execution);
  assert(vm_coverage_entries(coverage, 0) == 0);
  assert(!vm_coverage_cell(coverage, 0, 0)->attempted);
  assert(!vm_coverage_cell(coverage, 0, 1)->attempted);
  vm.coverage = NULL;
  vm_coverage_destroy(coverage);
  assert(!vm_execution_create(&vm, &function, NULL, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution);
  function.is_async = true;
  assert(!verify(&program, &error));
  assert(!execute(&vm, &function, NULL) && !strcmp(vm.error, expected) && !vm.execution);
  assert(!vm_execution_create(&vm, &function, NULL, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution);
  assert(!vm_execution_create_async(&vm, &function, NULL, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution);
  assert(!vm_execution_create_pending(&vm, &function, NULL, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution);
  VMCallable callable = {.function = &function};
  assert(vm_callable_valid(&vm, callable, 0));
  assert(!vm_execution_create_callable_async(&vm, callable, NULL, 0, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution);
  CaptureCheck capture_status;
  Value *closure = value_closure("main", NULL, 0, &capture_status);
  assert(closure && capture_status == CAPTURE_ALLOWED);
  callable.closure = closure;
  assert(vm_callable_valid(&vm, callable, 0));
  assert(!vm_execution_create_callable_async(&vm, callable, NULL, 0, NULL, NULL, &error));
  assert(!strcmp(error, expected) && !vm.execution && closure->refs == 1);
  release(closure);
  program.schema_owner = NULL;
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  vm.error = NULL;
  function.is_async = false;
  assert(verify(&program, &error));
  VMExecution *run = vm_execution_create(&vm, &function, NULL, NULL, NULL, &error);
  assert(run && !error && vm_execution_advance(run, 10) == VM_COMPLETED);
  assert(vm_execution_result(run)->kind == V_BOOL && vm_execution_result(run)->as.boolean);
  assert(vm_execution_destroy(run));
}

static void schema_function_lookup(void)
{
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}},
                          {.op = OP_RETURN}};
    Function functions[] = {{.name = "alpha", .pure = true, .ins = code, .ins_count = 2},
                            {.name = "main", .pure = true, .ins = code, .ins_count = 2},
                            {.name = "worker", .pure = true, .ins = code, .ins_count = 2},
                            {.name = "zulu", .is_async = true, .ins = code, .ins_count = 2}};
    uint32_t binders[] = {0, 0, 1, 0};
    VMSchemaType type = {SCHEMA_CORE, SCHEMA_BOOL, VM_SCHEMA_CLOSED, 0, 0};
    VMSchemaInput input = {.types = &type, .type_count = 1, .binders = binders, .binder_count = 4};
    VMSchemaFunction contracts[] = {{0, 0, 0, 0, 0, SCHEMA_PURE},
                                    {1, 1, 0, 0, 0, SCHEMA_PURE},
                                    {2, 2, 0, 0, 0, SCHEMA_PURE},
                                    {3, 3, 0, 0, 0, SCHEMA_ASYNC}};
    VMSchemaFunctions signatures = {contracts, 4, NULL, 0};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner =
        vm_schema_owner_create_with_functions(budget, &input, &signatures, &status);
    assert(owner && status == SCHEMA_OK);
    Program program = {
        .functions = functions, .count = 4, .schema_owner = owner, .typed_version = 10};
    const char *error = NULL;
    assert(verify(&program, &error));
    size_t baseline = vm_schema_budget_used(budget);
    for (size_t ordered = 0; ordered < 2; ordered++) {
        program.verified_function_order = ordered != 0;
        /* Unverified order must use pointer membership even with unsorted names. */
        functions[0].name = ordered ? "alpha" : "zulu";
        functions[3].name = ordered ? "zulu" : "alpha";
        VM vm = {.program = &program};
        Value *value = execute(&vm, &functions[0], NULL);
        assert(value && !vm.error && value->kind == V_BOOL && value->as.boolean);
        release(value);
        VMExecution *run = vm_execution_create_async(&vm, &functions[3], NULL, NULL, NULL, &error);
        assert(run && !error && vm_execution_advance(run, 10) == VM_COMPLETED);
        assert(vm_execution_result(run)->kind == V_BOOL && vm_execution_result(run)->as.boolean);
        assert(vm_execution_destroy(run));
        const char *names[] = {functions[0].name, "unknown", NULL};
        for (size_t i = 0; i < 3; i++) {
            Function foreign = functions[0];
            foreign.name = (char *)names[i];
            vm.error = NULL;
            assert(!execute(&vm, &foreign, NULL));
            assert(!strcmp(vm.error, "VM trap: invalid typed call environment") && !vm.execution);
        }
        assert(vm_schema_budget_used(budget) == baseline);
    }
    /* A readable member without a name retains the equality-only fallback. */
    functions[0].name = NULL;
    VM vm = {.program = &program};
    Value *value = execute(&vm, &functions[0], NULL);
    assert(value && !vm.error && value->kind == V_BOOL && value->as.boolean);
    release(value);
    functions[0].name = "alpha";
    VMSchemaHandle *generic = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &generic) == SCHEMA_OK);
    VMExecution *run = vm_execution_create_typed_pending(&vm, &functions[2], NULL, &generic, 1,
                                                         NULL, NULL, &error);
    assert(run && !error && vm_execution_advance(run, 10) == VM_COMPLETED);
    assert(vm_execution_result(run)->kind == V_BOOL && vm_execution_result(run)->as.boolean);
    assert(vm_execution_destroy(run));
    vm_schema_handle_release(generic);
    assert(vm_schema_budget_used(budget) == baseline);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void schema_direct_call_indices(void)
{
    for (size_t mode = 0; mode < 4; mode++) {
        bool generic = (mode & 1) != 0, async = (mode & 2) != 0;
        uint32_t binders[] = {generic ? 1 : 0, 0, generic ? 1 : 0}, parameter = 1;
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_UNIT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_CORE, SCHEMA_BOOL, VM_SCHEMA_CLOSED, 0, 0}};
        VMSchemaInput input = {
            .types = types, .type_count = 2, .binders = binders, .binder_count = 3};
        VMSchemaEffect effect = async ? SCHEMA_ASYNC : SCHEMA_PURE;
        VMSchemaFunction contracts[] = {
            {0, 0, 0, 1, 0, effect}, {1, 1, 0, 0, 0, effect}, {2, 2, 0, 1, 0, effect}};
        VMSchemaFunctions signatures = {contracts, 3, &parameter, 1};
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
        assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner =
            vm_schema_owner_create_with_functions(budget, &input, &signatures, &status);
        assert(owner && status == SCHEMA_OK);
        Instruction body[] = {{.op = OP_CALL, .name = "$unit"}, {.op = OP_RETURN}};
        uint32_t argument_type = 1;
        Instruction main_code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}},
                                   {.op = generic ? (async ? OP_TYPED_AWAIT_CALL : OP_TYPED_CALL)
                                                  : (async ? OP_AWAIT_CALL : OP_CALL),
                                    .arity = 1,
                                    .count = generic ? 1 : 0,
                                    .type_arguments = generic ? &argument_type : NULL},
                                   {.op = OP_RETURN}};
        char *parameters[] = {"value"};
        Function functions[] = {
            {.name = "alpha",
             .pure = !async,
             .is_async = async,
             .params = parameters,
             .param_count = 1,
             .ins = body,
             .ins_count = 2},
            {.name = "main", .pure = !async, .is_async = async, .ins = main_code, .ins_count = 3},
            {.name = "zulu",
             .pure = !async,
             .is_async = async,
             .params = parameters,
             .param_count = 1,
             .ins = body,
             .ins_count = 2}};
        Program program = {
            .functions = functions, .count = 3, .schema_owner = owner, .typed_version = 10};
        const char *error = NULL;
        size_t baseline = vm_schema_budget_used(budget);
        for (size_t target = 0; target < 3; target += 2) {
            main_code[1].name = functions[target].name;
            main_code[1].target = UINT32_MAX;
            assert(verify(&program, &error) && program.resolved_calls && program.verified_typed);
            assert(main_code[1].target == target &&
                   main_code[1].resolved_function == &functions[target]);
            VM vm = {.program = &program};
            Value *result = execute(&vm, &functions[1], NULL);
            assert(result && !vm.error && result->kind == V_UNIT);
            release(result);
            for (size_t bad = 0; bad < 6; bad++) {
                Function foreign = functions[target];
                main_code[1].target = bad == 0   ? 3
                                      : bad == 1 ? UINT32_MAX
                                      : bad == 2 ? (uint32_t)(2 - target)
                                                 : (uint32_t)target;
                main_code[1].resolved_function = bad == 3   ? &foreign
                                                 : bad == 4 ? NULL
                                                 : bad == 5 ? functions + 3
                                                            : &functions[target];
                vm.error = NULL;
                assert(!execute(&vm, &functions[1], NULL));
                assert(!strcmp(vm.error, "VM trap: invalid typed call environment") &&
                       !vm.execution);
                assert(vm_schema_budget_used(budget) == baseline);
            }
            /* Unpublished caches must be ignored even when their stored pair is stale. */
            program.resolved_calls = false;
            main_code[1].target = UINT32_MAX;
            vm.error = NULL;
            result = execute(&vm, &functions[1], NULL);
            assert(result && !vm.error && result->kind == V_UNIT);
            release(result);
            assert(verify(&program, &error));
            main_code[0].constant.tag = 5;
            vm.error = NULL;
            assert(!execute(&vm, &functions[1], NULL));
            assert(!strcmp(vm.error, "VM trap: typed argument mismatch"));
            main_code[0].constant.tag = 4;
            main_code[1].name = "missing";
            assert(!verify(&program, &error) && !program.resolved_calls && !program.verified_typed);
            assert(vm_schema_budget_used(budget) == baseline);
        }
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
    }
}

static void schema_direct_call_native_target(void)
{
    uint32_t binders[] = {1, 0, 0}, argument = 0, parameter = 0, payload = 1;
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_PATH, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_PARAMETER, 0, 0, 0, 0},
                            {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1}};
    VMSchemaRecord record = {SCHEMA_TOOLCHAIN, "", "", "core.panack", "Option", 0, 0, 0, false};
    VMSchemaInput input = {&record, 1, types, 3, &argument, 1, NULL, 0, binders, 3};
    VMSchemaEnum group = {0, 0, 2};
    VMSchemaVariant choices[] = {{"None", 0, 0}, {"Some", 0, 1}};
    VMSchemaVariants variants = {&group, 1, choices, 2, &payload, 1};
    VMSchemaFunction contracts[] = {{0, 1, 0, 1, 2, SCHEMA_PURE}, {1, 2, 0, 0, 2, SCHEMA_PURE}};
    VMSchemaFunctions signatures = {contracts, 2, &parameter, 1};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner =
        vm_schema_owner_create_full(budget, &input, &signatures, &variants, &status);
    assert(owner && status == SCHEMA_OK);
    Instruction body[] = {{.op = OP_TYPED_VARIANT, .target = 2}, {.op = OP_RETURN}};
    Instruction code[] = {
        {.op = OP_CONST, .constant = {.tag = 3, .text = "path", .text_length = 4}},
        {.op = OP_CALL, .arity = 1},
        {.op = OP_RETURN}};
    char *parameters[] = {"path"};
    Function functions[] = {{.name = "helper",
                             .pure = true,
                             .params = parameters,
                             .param_count = 1,
                             .ins = body,
                             .ins_count = 2},
                            {.name = "main", .pure = true, .ins = code, .ins_count = 3}};
    Program program = {
        .functions = functions, .count = 2, .schema_owner = owner, .typed_version = 10};
    const char *error = NULL;
    /* Verification regenerates the field's distinct meanings in both directions. */
    const char *names[] = {"path_filename", "helper", "path_filename"};
    for (size_t i = 0; i < 3; i++) {
        code[1].name = (char *)names[i];
        assert(verify(&program, &error) && program.resolved_calls);
        assert(code[1].target == (i == 1 ? 0 : 2));
        assert((code[1].resolved_function != NULL) == (i == 1));
        assert((code[1].resolved_builtin != NULL) == (i != 1));
    }
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void schema_captured_frame_admission(void) {
  char *names[] = {"capture", "argument"};
  Instruction instructions[] = {{.op = OP_LOAD, .name = "argument"}, {.op = OP_RETURN}};
  Function function = {.name = "typed", .is_async = true, .params = names,
                       .param_count = 2, .ins = instructions, .ins_count = 2};
  Program program = {.count = 1, .functions = &function};
  VM vm = {.program = &program};
  Value *capture = value_data(V_STR, (const uint8_t *)"capture", 7);
  Value *argument = value_data(V_STR, (const uint8_t *)"argument", 8);
  assert(capture && argument);
  CaptureCheck capture_status;
  Value *closure = value_closure("typed", &capture, 1, &capture_status);
  assert(closure && capture_status == CAPTURE_ALLOWED);
  VMCallable callable = {&function, closure};
  assert(vm_callable_valid(&vm, callable, 1));
  const char *error = NULL;
  VMExecution *run = vm_execution_create_callable_async(&vm, callable, &argument, 1, NULL, NULL, &error);
  assert(run && vm_execution_advance(run, 10) == VM_COMPLETED);
  assert(vm_execution_result(run) == argument && vm_execution_destroy(run));

  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaType type = {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  uint32_t binder = 0, parameters[] = {0, 0};
  VMSchemaInput input = {.types = &type, .type_count = 1, .binders = &binder, .binder_count = 1};
  VMSchemaFunction contract = {0, 0, 0, 2, 0, SCHEMA_ASYNC};
  VMSchemaFunctions contracts = {&contract, 1, parameters, 2};
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &contracts, &status);
  assert(owner && status == SCHEMA_OK);
  program.schema_owner = owner;
  assert(verify_schema_functions(&program, &error));
  size_t capture_refs = capture->refs, argument_refs = argument->refs, closure_refs = closure->refs;
  assert(!vm_execution_create_callable_async(&vm, callable, &argument, 1, NULL, NULL, &error));
  assert(!strcmp(error, "VM trap: typed artifact execution is not implemented") && !vm.execution);
  assert(capture->refs == capture_refs && argument->refs == argument_refs && closure->refs == closure_refs);
  Value *ordinary[] = {capture, argument};
  assert(!vm_execution_create(&vm, &function, ordinary, NULL, NULL, &error));
  assert(!strcmp(error, "VM trap: typed artifact execution is not implemented") && !vm.execution);
  assert(capture->refs == capture_refs && argument->refs == argument_refs && closure->refs == closure_refs);
  release(closure); release(capture); release(argument);
  program.schema_owner = NULL;
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void collection_schemas(void) {
  uint32_t binders[] = {1, 1, 1};
  /* The last backing slot is padding, outside the logical argument count. */
  uint32_t arguments[] = {3, 3, 0, 3, 7, 3, 0, 0, 0, 0, 1, 1, 0, 12, 0};
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_RANGE, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 0, 1, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_SET, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 2, 2},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 4, 1},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 5, 2},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 7, 1},
    {SCHEMA_COLLECTION, SCHEMA_SET, VM_SCHEMA_CLOSED, 8, 1},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 9, 2},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 11, 2},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 13, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 7, 1}
  };
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "main", "Box", 2, 0, 1, false};
  VMSchemaField field = {"label", 0};
  VMSchemaInput input = {&record, 1, types, 16, arguments, 14, &field, 1, binders, 3};
  uint32_t parameter = 8;
  VMSchemaFunction function = {0, 0, 0, 1, 7, SCHEMA_PURE};
  VMSchemaFunctions functions = {&function, 1, &parameter, 1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
  assert(owner && status == SCHEMA_OK);
  VMSchemaHandle *nat = NULL, *expected = NULL, *map = NULL, *reverse = NULL;
  VMSchemaHandle *array = NULL, *set = NULL, *box = NULL, *range = NULL;
  assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &range) == SCHEMA_OK);
  assert(vm_schema_handle_kind(range) == SCHEMA_CORE && vm_schema_handle_target(range) == SCHEMA_RANGE);
  assert(vm_schema_resolve(owner, 10, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 11, VM_SCHEMA_CLOSED, NULL, 0, &set) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 12, VM_SCHEMA_CLOSED, NULL, 0, &map) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 13, VM_SCHEMA_CLOSED, NULL, 0, &reverse) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 14, VM_SCHEMA_CLOSED, NULL, 0, &expected) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 15, VM_SCHEMA_CLOSED, NULL, 0, &box) == SCHEMA_OK);
  bool equal;
  assert(vm_schema_handle_equal(array, set, &equal) == SCHEMA_OK && !equal);
  assert(vm_schema_handle_equal(array, box, &equal) == SCHEMA_OK && !equal);
  assert(vm_schema_handle_equal(map, reverse, &equal) == SCHEMA_OK && !equal);
  VMSchemaHandle *text = NULL, *same = NULL;
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 9, 0, &text, 1, &same) == SCHEMA_OK);
  /* Change one position at a time: both keys and values contribute identity. */
  assert(vm_schema_handle_equal(map, same, &equal) == SCHEMA_OK && !equal);
  assert(vm_schema_handle_equal(reverse, same, &equal) == SCHEMA_OK && !equal);
  VMSchemaCall *call = NULL;
  assert(vm_schema_call_create(owner, 0, &nat, 1, &call) == SCHEMA_OK);
  assert(vm_schema_handle_equal(vm_schema_call_parameter(call, 0), expected, &equal) == SCHEMA_OK && equal);
  assert(vm_schema_handle_equal(vm_schema_call_result(call), map, &equal) == SCHEMA_OK && equal);
  assert(vm_schema_handle_kind(array) == SCHEMA_COLLECTION && vm_schema_handle_target(array) == SCHEMA_ARRAY);
  assert(vm_schema_handle_target(set) == SCHEMA_SET && vm_schema_handle_arity(set) == 1);
  assert(vm_schema_handle_target(map) == SCHEMA_MAP && vm_schema_handle_arity(map) == 2);
  assert(vm_schema_handle_target(vm_schema_handle_argument(map, 0)) == SCHEMA_STR);
  assert(vm_schema_handle_target(vm_schema_handle_argument(map, 1)) == SCHEMA_NAT);
  /* Isolated invalid forms; a retained valid owner keeps rollback measurable. */
  types[5].target = 3; rejected(budget, &input, SCHEMA_INVALID); types[5].target = SCHEMA_ARRAY;
  types[5].argument_count = 2; rejected(budget, &input, SCHEMA_INVALID); types[5].argument_count = 1;
  types[6].argument_count = 0; rejected(budget, &input, SCHEMA_INVALID); types[6].argument_count = 1;
  types[7].argument_count = 1; rejected(budget, &input, SCHEMA_INVALID); types[7].argument_count = 2;
  types[5].binder = 0; rejected(budget, &input, SCHEMA_INVALID); types[5].binder = VM_SCHEMA_CLOSED;
  arguments[0] = 5; rejected(budget, &input, SCHEMA_INVALID); arguments[0] = 3;
  types[13].argument_start = 13;
  rejected(budget, &input, SCHEMA_INVALID); types[13].argument_start = 11;
  arguments[2] = 3; arguments[3] = 4; rejected(budget, &input, SCHEMA_INVALID);
  arguments[2] = 0; arguments[3] = 4; /* Valid shape, foreign scope for the function. */
  size_t before = vm_schema_budget_used(budget);
  assert(!vm_schema_owner_create_with_functions(budget, &input, &functions, &status));
  assert(status == SCHEMA_INVALID && vm_schema_budget_used(budget) == before);
  arguments[2] = 4; arguments[3] = 0; function.result = 2;
  /* A closed value must not erase the key's foreign scope through Array[Map]. */
  assert(!vm_schema_owner_create_with_functions(budget, &input, &functions, &status));
  assert(status == SCHEMA_INVALID && vm_schema_budget_used(budget) == before);
  function.result = 7; arguments[2] = 0;
  arguments[3] = 3;
  types[2].argument_count = 1; rejected(budget, &input, SCHEMA_INVALID); types[2].argument_count = 0;
  types[2].target = SCHEMA_VOID + 1; rejected(budget, &input, SCHEMA_INVALID);
  VMSchemaHandle *escaped = vm_schema_call_parameter(call, 0);
  assert(vm_schema_handle_retain(escaped));
  vm_schema_call_release(call);
  vm_schema_handle_release(nat); vm_schema_handle_release(range);
  vm_schema_handle_release(expected); vm_schema_handle_release(map); vm_schema_handle_release(reverse);
  vm_schema_handle_release(array); vm_schema_handle_release(set); vm_schema_handle_release(box);
  vm_schema_handle_release(text); vm_schema_handle_release(same);
  vm_schema_owner_release(owner);
  vm_schema_budget_close(budget); vm_schema_budget_release(budget);
  assert(vm_schema_handle_target(vm_schema_handle_argument(escaped, 0)) == SCHEMA_MAP);
  vm_schema_handle_release(escaped);
}

static void collection_schema_bytes_and_depth(void) {
  const uint8_t bytes[] = {
    0,0,0,0, 0,0,0,6, 0,0,0,4, 0,0,0,0, 0,0,0,0,
    0, 0,0,0,5, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    0, 0,0,0,0, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    3, 0,0,0,1, 255,255,255,255, 0,0,0,0, 0,0,0,2,
    3, 0,0,0,0, 255,255,255,255, 0,0,0,2, 0,0,0,1,
    3, 0,0,0,2, 255,255,255,255, 0,0,0,3, 0,0,0,1,
    0, 0,0,0,11, 255,255,255,255, 0,0,0,0, 0,0,0,0,
    0,0,0,0, 0,0,0,1, 0,0,0,2, 0,0,0,0
  };
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  assert(budget);
  VMSchemaOwner *owner = NULL;
  assert(decode_schema(bytes, sizeof(bytes), budget, &owner) == SCHEMA_OK);
  VMSchemaHandle *array = NULL;
  assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_OK);
  assert(vm_schema_handle_kind(array) == SCHEMA_COLLECTION && vm_schema_handle_target(array) == SCHEMA_ARRAY);
  VMSchemaHandle *map = vm_schema_handle_argument(array, 0);
  assert(vm_schema_handle_target(map) == SCHEMA_MAP && vm_schema_handle_arity(map) == 2);
  assert(vm_schema_handle_target(vm_schema_handle_argument(map, 0)) == SCHEMA_STR);
  assert(vm_schema_handle_target(vm_schema_handle_argument(map, 1)) == SCHEMA_NAT);
  assert(vm_schema_type(owner, 4)->target == SCHEMA_SET && vm_schema_type(owner, 5)->target == SCHEMA_RANGE);
  vm_schema_handle_release(array); vm_schema_owner_release(owner);
  for (size_t n = 0; n < sizeof(bytes); n++) wire_rejected(budget, bytes, n, SCHEMA_INVALID);
  uint32_t arguments[VM_SCHEMA_MAX_DEPTH];
  VMSchemaType types[VM_SCHEMA_MAX_DEPTH + 1];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  for (uint32_t i = 1; i <= VM_SCHEMA_MAX_DEPTH; i++) {
    arguments[i - 1] = i - 1;
    types[i] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, i - 1, 1};
  }
  VMSchemaInput input = {.types = types, .type_count = VM_SCHEMA_MAX_DEPTH,
                         .arguments = arguments, .argument_count = VM_SCHEMA_MAX_DEPTH - 1};
  VMSchemaStatus status;
  owner = vm_schema_owner_create(budget, &input, &status);
  assert(owner && status == SCHEMA_OK);
  assert(vm_schema_resolve(owner, VM_SCHEMA_MAX_DEPTH - 1, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_OK);
  vm_schema_handle_release(array); vm_schema_owner_release(owner);
  input.type_count++; input.argument_count++;
  rejected(budget, &input, SCHEMA_LIMIT);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void record_member_schemas(void) {
  uint32_t binders[] = {0, 2}, arguments[] = {0, 1, 2, 3, 5};
  VMSchemaRecord records[] = {
    {SCHEMA_STANDALONE, "", "", "m", "Pair", 1, 1, 3, false},
    {SCHEMA_STANDALONE, "", "", "m", "Empty", 0, 0, 0, false}
  };
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_PARAMETER, 0, 1, 0, 0},
    {SCHEMA_PARAMETER, 1, 1, 0, 0},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 2},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 2},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 4, 1},
    {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0}
  };
  VMSchemaField fields[] = {{"unused", 1}, {"first", 2}, {"second", 3}, {"children", 6}};
  VMSchemaInput input = {records, 2, types, 8, arguments, 5, fields, 4, binders, 2};
  size_t limit = SIZE_MAX;
  for (size_t pass = 0; pass < 2; pass++) {
    VMSchemaBudget *budget = vm_schema_budget_create(limit); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    VMSchemaHandle *pair = NULL, *first = NULL, *second = NULL, *children = NULL;
    assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &pair) == SCHEMA_OK);
    size_t before = vm_schema_budget_used(budget);
    assert(vm_schema_record_field(pair, 0, &first) == SCHEMA_OK &&
           first == vm_schema_handle_argument(pair, 0) && vm_schema_handle_target(first) == SCHEMA_STR);
    assert(vm_schema_record_field(pair, 1, &second) == SCHEMA_OK &&
           second == vm_schema_handle_argument(pair, 1) && vm_schema_handle_target(second) == SCHEMA_INT);
    assert(vm_schema_budget_used(budget) == before);
    if (pass == 0) {
      assert(vm_schema_record_field(pair, 2, &children) == SCHEMA_OK);
      limit = vm_schema_budget_used(budget) - 1; /* Fail after the recursive Pair allocation. */
      assert(vm_schema_handle_kind(children) == SCHEMA_COLLECTION && vm_schema_handle_target(children) == SCHEMA_ARRAY);
      bool equal;
      assert(vm_schema_handle_equal(pair, vm_schema_handle_argument(children, 0), &equal) == SCHEMA_OK && equal);
    } else {
      children = pair;
      assert(vm_schema_record_field(pair, 2, &children) == SCHEMA_LIMIT && !children);
      assert(vm_schema_budget_used(budget) == before);
    }
    VMSchemaHandle *bad = pair;
    assert(vm_schema_record_field(pair, 3, &bad) == SCHEMA_INVALID && !bad);
    assert(vm_schema_record_field(pair, SIZE_MAX, &bad) == SCHEMA_INVALID && !bad);
    assert(vm_schema_record_field(first, 0, &bad) == SCHEMA_INVALID && !bad);
    assert(vm_schema_record_field(NULL, 0, &bad) == SCHEMA_INVALID && !bad);
    assert(vm_schema_record_field(pair, 0, NULL) == SCHEMA_INVALID);
    vm_schema_owner_release(owner);
    vm_schema_budget_close(budget);
    bad = pair;
    assert(vm_schema_record_field(pair, 0, &bad) == SCHEMA_CLOSED && !bad);
    vm_schema_handle_release(pair); vm_schema_handle_release(second);
    vm_schema_budget_release(budget);
    assert(vm_schema_handle_target(first) == SCHEMA_STR);
    vm_schema_handle_release(first); vm_schema_handle_release(children);
  }
  /* A zero-field record is valid metadata but has no field to resolve. */
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaHandle *empty = NULL, *out = NULL;
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &empty) == SCHEMA_OK);
  assert(vm_schema_record_field(empty, 0, &out) == SCHEMA_INVALID && !out);
  vm_schema_handle_release(empty);
  VMSchemaHandle *text = NULL, *deep = NULL;
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
  deep = text; assert(vm_schema_handle_retain(deep));
  for (size_t depth = 2; depth <= VM_SCHEMA_MAX_DEPTH; depth++) {
    VMSchemaHandle *args[] = {text, deep}, *next = NULL;
    assert(vm_schema_resolve(owner, 5, 1, args, 2, &next) == SCHEMA_OK);
    vm_schema_handle_release(deep); deep = next;
    if (depth == VM_SCHEMA_MAX_DEPTH - 1) {
      assert(vm_schema_record_field(deep, 2, &out) == SCHEMA_OK);
      vm_schema_handle_release(out);
    }
  }
  size_t before = vm_schema_budget_used(budget);
  out = deep;
  assert(vm_schema_record_field(deep, 2, &out) == SCHEMA_LIMIT && !out);
  assert(vm_schema_budget_used(budget) == before);
  vm_schema_handle_release(deep); vm_schema_handle_release(text);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  /* Declaration 1 is now a nongeneric record with one Int field. Its numeric
   * target and arity deliberately coincide with the returned core Int handle. */
  records[1].field_count = 1;
  budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &empty) == SCHEMA_OK);
  assert(vm_schema_record_field(empty, 0, &out) == SCHEMA_OK);
  assert(vm_schema_handle_kind(out) == SCHEMA_CORE && vm_schema_handle_target(out) == SCHEMA_INT);
  VMSchemaHandle *bad = empty;
  assert(vm_schema_record_field(out, 0, &bad) == SCHEMA_INVALID && !bad);
  vm_schema_handle_release(out); vm_schema_handle_release(empty);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void scalar_value_contracts(void) {
  const struct { VMSchemaCore schema; ValueKind value; } cases[] = {
    {SCHEMA_NAT, V_NAT}, {SCHEMA_INT, V_INT}, {SCHEMA_DEC, V_DEC},
    {SCHEMA_RAT, V_RAT}, {SCHEMA_BOOL, V_BOOL}, {SCHEMA_STR, V_STR},
    {SCHEMA_BYTES, V_BYTES}, {SCHEMA_PATH, V_PATH}, {SCHEMA_UNIT, V_UNIT},
    {SCHEMA_DURATION, V_DURATION}, {SCHEMA_INSTANT, V_INSTANT}, {SCHEMA_RANGE, V_RANGE}
  };
  VMSchemaType types[14];
  for (size_t i = 0; i < 12; i++)
    types[i] = (VMSchemaType){SCHEMA_CORE, cases[i].schema, VM_SCHEMA_CLOSED, 0, 0};
  types[12] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1};
  types[13] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0};
  uint32_t argument = 0, binder = 0;
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "m", "Nat", 0, 0, 0, false};
  VMSchemaInput input = {&record, 1, types, 14, &argument, 1, NULL, 0, &binder, 1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaHandle *handles[14] = {0};
  for (size_t i = 0; i < 14; i++)
    assert(vm_schema_resolve(owner, (uint32_t)i, VM_SCHEMA_CLOSED, NULL, 0, &handles[i]) == SCHEMA_OK);
  size_t before = vm_schema_budget_used(budget);
  /* Tag-only probes exercise the complete dispatch matrix. Payloads are not
   * inspected: this boundary relies on existing VM constructor invariants. */
  for (size_t i = 0; i < 14; i++) {
    for (int kind = V_PATH; kind <= V_WORKER_ENDPOINT; kind++) {
      Value probe = {.refs = 1, .kind = (ValueKind)kind};
      bool expected = i < 12 && (kind == (int)cases[i].value ||
                                 (cases[i].schema == SCHEMA_INT && kind == V_NAT));
      assert(vm_schema_scalar_accepts(handles[i], &probe) == expected);
      if (i < 12) {
        bool matches = !expected;
        assert(vm_schema_structural_check(handles[i], &probe, &matches) == SCHEMA_OK);
        assert(matches == expected);
      }
      assert(probe.kind == (ValueKind)kind && probe.refs == 1);
    }
    assert(!vm_schema_scalar_accepts(handles[i], NULL));
  }
  Value *nat = value_size(1); assert(nat);
  Value *integer = value_big(V_INT, &nat->as.integer); assert(integer);
  assert(value_equal(nat, integer) == VALUE_UNEQUAL);
  assert(vm_schema_scalar_accepts(handles[1], nat));
  assert(vm_schema_scalar_accepts(handles[1], integer));
  assert(!vm_schema_scalar_accepts(handles[0], integer));
  assert(nat->kind == V_NAT && nat->refs == 1 && integer->kind == V_INT && integer->refs == 1);
  assert(value_equal(nat, integer) == VALUE_UNEQUAL);
  assert(!vm_schema_scalar_accepts(NULL, nat));
  PnBigInt negative_number = nat->as.integer; /* value_big copies the borrowed limbs. */
  negative_number.sign = -1;
  Value *negative = value_big(V_INT, &negative_number); assert(negative);
  assert(vm_schema_scalar_accepts(handles[1], negative));
  assert(!vm_schema_scalar_accepts(handles[0], negative));
  assert(negative->as.integer.sign == -1 && negative->kind == V_INT && negative->refs == 1);
  Value *singletons[] = {value_bool(true), value_bool(false), value_unit(), value_void()};
  for (size_t i = 0; i < 4; i++) {
    assert(singletons[i]->refs == SIZE_MAX);
    assert(vm_schema_scalar_accepts(handles[4], singletons[i]) == (i < 2));
    assert(vm_schema_scalar_accepts(handles[8], singletons[i]) == (i == 2));
    assert(singletons[i]->refs == SIZE_MAX);
  }
  vm_schema_owner_release(owner); vm_schema_budget_close(budget);
  assert(vm_schema_scalar_accepts(handles[1], nat)); /* Read-only after host closure. */
  bool matches = false;
  assert(vm_schema_structural_check(handles[1], nat, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_structural_check(handles[1], value_void(), &matches) == SCHEMA_OK && !matches);
  assert(vm_schema_structural_check(handles[1], nat, NULL) == SCHEMA_INVALID);
  assert(vm_schema_budget_used(budget) == before);
  release(nat); release(integer); release(negative);
  for (size_t i = 0; i < 14; i++) vm_schema_handle_release(handles[i]);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static VMSchemaOwner *shallow_resolution_owner(VMSchemaBudget *budget)
{
    uint32_t binder = 1;
    uint32_t arguments[] = {0, 0, 1, 2, 3, 4, 0, 2, 0, 0, 1, 2, 3, 4, 0, 2, 4, 5, 2};
    VMSchemaType types[] = {{SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_PARAMETER, 0, 0, 0, 0},
                            {SCHEMA_PARAMETER, 0, 0, 0, 0},
                            {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 8},
                            {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 8, 9},
                            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 17, 1},
                            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 18, 1}};
    VMSchemaInput input = {.types = types,
                           .type_count = 9,
                           .arguments = arguments,
                           .argument_count = 19,
                           .binders = &binder,
                           .binder_count = 1};
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
    assert(owner && status == SCHEMA_OK);
    return owner;
}

static void shallow_resolution_contracts(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaOwner *owner = shallow_resolution_owner(budget);
    VMSchemaHandle *nat = NULL, *root = NULL;
    assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
    size_t baseline = vm_schema_budget_used(budget), complete[2];
    for (size_t width = 0; width < 2; width++) {
        assert(vm_schema_resolve(owner, (uint32_t)(5 + width), 0, &nat, 1, &root) == SCHEMA_OK);
        complete[width] = vm_schema_budget_used(budget);
        VMSchemaHandle *first = vm_schema_handle_argument(root, 0);
        assert(first == vm_schema_handle_argument(root, 1));
        assert(first == vm_schema_handle_argument(root, 6));
        assert(first != vm_schema_handle_argument(root, 2));
        bool equal = false;
        assert(vm_schema_handle_equal(first, vm_schema_handle_argument(root, 2), &equal) ==
                   SCHEMA_OK &&
               equal);
        for (size_t i = 3; i <= 5; i++) {
            assert(vm_schema_handle_argument(root, i) == nat);
        }
        assert(vm_schema_handle_argument(root, 7) == nat);
        vm_schema_handle_release(root);
        assert(vm_schema_budget_used(budget) == baseline);
        assert(vm_schema_resolve(owner, (uint32_t)(5 + width), VM_SCHEMA_CLOSED, NULL, 0, &root) ==
                   SCHEMA_INVALID &&
               !root);
        assert(vm_schema_budget_used(budget) == baseline);
    }
    assert(complete[1] == complete[0] + sizeof(VMSchemaHandle *));
    assert(vm_schema_resolve(owner, 7, 0, &nat, 1, &root) == SCHEMA_OK);
    assert(vm_schema_handle_kind(vm_schema_handle_argument(root, 0)) == SCHEMA_CALLABLE);
    vm_schema_handle_release(root);
    VMSchemaOwner *foreign = shallow_resolution_owner(budget);
    VMSchemaHandle *foreign_nat = NULL;
    assert(vm_schema_resolve(foreign, 4, VM_SCHEMA_CLOSED, NULL, 0, &foreign_nat) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 5, 0, &foreign_nat, 1, &root) == SCHEMA_INVALID && !root);
    vm_schema_handle_release(foreign_nat);
    vm_schema_owner_release(foreign);
    VMSchemaHandle *deep = nat;
    assert(vm_schema_handle_retain(deep));
    for (size_t depth = 1; depth < VM_SCHEMA_MAX_DEPTH; depth++) {
        VMSchemaHandle *next = NULL;
        assert(vm_schema_resolve(owner, 8, 0, &deep, 1, &next) == SCHEMA_OK);
        vm_schema_handle_release(deep);
        deep = next;
    }
    size_t deep_charge = vm_schema_budget_used(budget);
    for (uint32_t expression = 5; expression <= 6; expression++) {
        assert(vm_schema_resolve(owner, expression, 0, &deep, 1, &root) == SCHEMA_LIMIT && !root);
        assert(vm_schema_budget_used(budget) == deep_charge);
    }
    vm_schema_handle_release(deep);
    vm_schema_budget_close(budget);
    assert(vm_schema_resolve(owner, 5, 0, &nat, 1, &root) == SCHEMA_CLOSED && !root);
    vm_schema_handle_release(nat);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
    for (size_t width = 0; width < 2; width++) {
        for (size_t shortfall = 0; shortfall < 2; shortfall++) {
            budget = vm_schema_budget_create(complete[width] - shortfall);
            assert(budget);
            owner = shallow_resolution_owner(budget);
            assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
            assert(vm_schema_resolve(owner, (uint32_t)(5 + width), 0, &nat, 1, &root) ==
                   (shortfall ? SCHEMA_LIMIT : SCHEMA_OK));
            assert((root == NULL) == (shortfall != 0));
            if (root) {
                assert(vm_schema_budget_used(budget) == complete[width]);
            }
            vm_schema_handle_release(root);
            assert(vm_schema_budget_used(budget) == baseline);
            vm_schema_handle_release(nat);
            vm_schema_owner_release(owner);
            assert(!vm_schema_budget_used(budget));
            vm_schema_budget_release(budget);
        }
    }
}

static void scalar_and_identity_work_boundaries(void)
{
    uint32_t binder = 0;
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0}};
    VMSchemaRecord declaration = {SCHEMA_STANDALONE, "", "", "fixture", "Number", 0, 0, 1, false};
    VMSchemaField field = {"value", 0};
    VMSchemaInput input = {&declaration, 1, types, 2, NULL, 0, &field, 1, &binder, 1};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
    assert(owner);
    VMSchemaHandle *scalar = NULL, *nominal = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &scalar) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &nominal) == SCHEMA_OK);
    Value *number = value_size(1), *record = NULL;
    assert(number);
    assert(vm_schema_record_create(nominal, &number, 1, &record) == SCHEMA_OK);
    size_t baseline = vm_schema_budget_used(budget);
    const size_t seeds[] = {0, VM_SCHEMA_MAX_VALUE_WORK - 2, VM_SCHEMA_MAX_VALUE_WORK - 1,
                            VM_SCHEMA_MAX_VALUE_WORK, VM_SCHEMA_MAX_VALUE_WORK + 1,
                            SIZE_MAX - 1, SIZE_MAX};
    for (size_t i = 0; i < sizeof(seeds) / sizeof(*seeds); i++) {
        size_t work = seeds[i];
        bool matches = true, fits = work <= VM_SCHEMA_MAX_VALUE_WORK - 2;
        assert(vm_schema_runtime_check_work(nominal, record, &matches, &work) ==
               (fits ? SCHEMA_OK : SCHEMA_LIMIT));
        assert(matches == fits);
        size_t expected =
            seeds[i] >= VM_SCHEMA_MAX_VALUE_WORK ? seeds[i] : seeds[i] + (fits ? 2 : 1);
        assert(work == expected);
        for (size_t mismatch = 0; mismatch < 2; mismatch++) {
            Value *member = mismatch ? value_bool(false) : number;
            Value probe = {.kind = V_RECORD, .as.named = {.count = 1, .values = &member}};
            work = seeds[i];
            matches = true;
            assert(vm_schema_nominal_members_check_work(nominal, &probe, 0, &matches, &work) ==
                   (fits ? SCHEMA_OK : SCHEMA_LIMIT));
            expected = seeds[i] >= VM_SCHEMA_MAX_VALUE_WORK ? seeds[i] + 1 : seeds[i] + 2;
            assert(work == expected && matches == (fits && !mismatch));
        }
    }
    Value *missing = NULL;
    Value probe = {.kind = V_RECORD, .as.named = {.count = 1, .values = &missing}};
    size_t work = 17;
    bool matches = true;
    assert(vm_schema_nominal_members_check_work(nominal, &probe, 0, &matches, &work) ==
           SCHEMA_INVALID);
    assert(!matches && work == 17);
    assert(vm_schema_structural_check(NULL, number, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_structural_check(scalar, NULL, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_handle_equal(nominal, nominal, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_handle_equal(NULL, nominal, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_budget_used(budget) == baseline);
    release(record);
    release(number);
    vm_schema_handle_release(scalar);
    vm_schema_handle_release(nominal);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void structural_value_contracts(void) {
  uint32_t args[] = {0, 1, 2, 0, 3, 4, 1, 4}, binder = 0;
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "m", "Item", 0, 0, 0, false};
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 1, 2},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_SET, VM_SCHEMA_CLOSED, 3, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 4, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 5, 1},
    {SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 6, 2}
  };
  VMSchemaInput input = {&record, 1, types, 9, args, 8, NULL, 0, &binder, 1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaHandle *handles[9];
  for (size_t i = 0; i < 9; i++) assert(vm_schema_resolve(owner, (uint32_t)i,
      VM_SCHEMA_CLOSED, NULL, 0, &handles[i]) == SCHEMA_OK);
  Value *nat = value_size(1), *str = value_data(V_STR, (const uint8_t *)"key", 3);
  assert(nat && str);
  Value *array = value_sequence(V_ARRAY, &nat, 1); assert(array);
  Value *entries[] = {str, array};
  Value *map = value_sequence(V_MAP, entries, 2); assert(map);
  Value *outer = value_sequence(V_ARRAY, &map, 1); assert(outer);
  Value *set = value_sequence(V_SET, &nat, 1); assert(set);
  bool matches = false;
  assert(vm_schema_structural_check(handles[6], outer, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_structural_check(handles[5], set, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_structural_check(handles[2], set, &matches) == SCHEMA_OK && !matches);
  entries[0] = nat;
  Value *wrong_key = value_sequence(V_MAP, entries, 2); assert(wrong_key);
  assert(vm_schema_structural_check(handles[3], wrong_key, &matches) == SCHEMA_OK && !matches);
  entries[0] = str; entries[1] = str;
  Value *wrong_value = value_sequence(V_MAP, entries, 2); assert(wrong_value);
  assert(vm_schema_structural_check(handles[3], wrong_value, &matches) == SCHEMA_OK && !matches);
  Value *bad_array = value_sequence(V_ARRAY, &str, 1); assert(bad_array);
  entries[1] = bad_array;
  Value *nested_bad = value_sequence(V_MAP, entries, 2); assert(nested_bad);
  assert(vm_schema_structural_check(handles[3], nested_bad, &matches) == SCHEMA_OK && !matches);
  Value *empty = value_sequence(V_ARRAY, NULL, 0); assert(empty);
  assert(vm_schema_structural_check(handles[2], empty, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_structural_check(handles[7], empty, &matches) == SCHEMA_INVALID && !matches);
  Value *empty_map = value_sequence(V_MAP, NULL, 0); assert(empty_map);
  assert(vm_schema_structural_check(handles[8], empty_map, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_runtime_check(handles[8], empty_map, &matches) == SCHEMA_OK && matches);
  release(empty_map);
  /* Two schema visits, the array and two elements fit exactly. A bad
   * second element must win over any limit on a later element. */
  Value *leaves[] = {nat, nat, nat};
  Value flat = {.kind = V_ARRAY, .as.sequence = {.items = leaves, .count = 3}};
  size_t array_work = VM_SCHEMA_MAX_VALUE_WORK - 5;
  assert(vm_schema_runtime_check_work(handles[2], &flat, &matches, &array_work) == SCHEMA_LIMIT &&
         !matches && array_work == VM_SCHEMA_MAX_VALUE_WORK + 1);
  leaves[1] = str;
  array_work = VM_SCHEMA_MAX_VALUE_WORK - 5;
  assert(vm_schema_runtime_check_work(handles[2], &flat, &matches, &array_work) == SCHEMA_OK &&
         !matches && array_work == VM_SCHEMA_MAX_VALUE_WORK);
  array_work = VM_SCHEMA_MAX_VALUE_WORK - 4;
  assert(vm_schema_runtime_check_work(handles[2], &flat, &matches, &array_work) == SCHEMA_LIMIT &&
         !matches && array_work == VM_SCHEMA_MAX_VALUE_WORK + 1);
  /* The scalar set costs two schema visits, one root and one element.
   * The map costs three schema visits, one root and three per entry
   * (key, value, handle comparison). */
  Value *item = NULL;
  assert(vm_schema_record_create(handles[4], NULL, 0, &item) == SCHEMA_OK);
  Value *pairs[] = {str, item, str, item};
  Value checked = {.kind = V_MAP, .as.sequence = {.items = pairs, .count = 4}};
  for (size_t remaining = 1; remaining <= 10; remaining++) {
    size_t work = VM_SCHEMA_MAX_VALUE_WORK - remaining;
    VMSchemaStatus result = vm_schema_runtime_check_work(handles[5], set, &matches, &work);
    assert(result == (remaining < 4 ? SCHEMA_LIMIT : SCHEMA_OK) && matches == (remaining >= 4));
    assert(work == (remaining < 4 ? VM_SCHEMA_MAX_VALUE_WORK + 1 : VM_SCHEMA_MAX_VALUE_WORK - remaining + 4));
    work = VM_SCHEMA_MAX_VALUE_WORK - remaining;
    result = vm_schema_runtime_check_work(handles[8], &checked, &matches, &work);
    assert(result == (remaining < 10 ? SCHEMA_LIMIT : SCHEMA_OK) && matches == (remaining == 10));
    assert(work == VM_SCHEMA_MAX_VALUE_WORK + (remaining != 6 && remaining < 9 ? 1u : 0u));
  }
  size_t work = VM_SCHEMA_MAX_VALUE_WORK - 8;
  pairs[2] = nat;
  assert(vm_schema_runtime_check_work(handles[8], &checked, &matches, &work) == SCHEMA_OK &&
         !matches && work == VM_SCHEMA_MAX_VALUE_WORK);
  pairs[2] = str;
  pairs[3] = NULL;
  work = VM_SCHEMA_MAX_VALUE_WORK - 9;
  assert(vm_schema_runtime_check_work(handles[8], &checked, &matches, &work) == SCHEMA_OK &&
         !matches && work == VM_SCHEMA_MAX_VALUE_WORK);
  Value unstamped = {.kind = V_RECORD};
  pairs[3] = &unstamped;
  assert(vm_schema_runtime_check(handles[8], &checked, &matches) == SCHEMA_OK && !matches);
  checked.as.sequence.count = 3;
  assert(vm_schema_runtime_check(handles[8], &checked, &matches) == SCHEMA_OK && !matches);
  release(item);
  Value *late_items[] = {nat, str};
  Value *late_array = value_sequence(V_ARRAY, late_items, 2); assert(late_array);
  Value *late_set = value_sequence(V_SET, late_items, 2); assert(late_set);
  assert(vm_schema_structural_check(handles[2], late_array, &matches) == SCHEMA_OK && !matches);
  assert(vm_schema_structural_check(handles[5], late_set, &matches) == SCHEMA_OK && !matches);
  Value *late_entries[] = {str, array, nat, array};
  Value *late_map = value_sequence(V_MAP, late_entries, 4); assert(late_map);
  assert(vm_schema_structural_check(handles[3], late_map, &matches) == SCHEMA_OK && !matches);
  release(late_map);
  late_entries[2] = str; late_entries[3] = bad_array;
  late_map = value_sequence(V_MAP, late_entries, 4); assert(late_map);
  assert(vm_schema_structural_check(handles[3], late_map, &matches) == SCHEMA_OK && !matches);
  release(late_map); release(late_set); release(late_array);
  Value *odd = value_sequence(V_MAP, &str, 1); assert(odd);
  assert(vm_schema_structural_check(handles[3], odd, &matches) == SCHEMA_OK && !matches);
  Value *null_item = NULL;
  Value *null_array = value_sequence(V_ARRAY, &null_item, 1); assert(null_array);
  assert(vm_schema_structural_check(handles[2], null_array, &matches) == SCHEMA_OK && !matches);
  release(odd); release(null_array);
  assert(vm_schema_structural_check(NULL, nat, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_structural_check(handles[0], NULL, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_structural_check(handles[0], nat, NULL) == SCHEMA_INVALID);
  /* Two schema visits and one container visit leave this many leaf visits. */
  size_t length = VM_SCHEMA_MAX_VALUE_WORK - 3;
  Value **items = calloc(length + 1, sizeof(*items)); assert(items);
  for (size_t i = 0; i <= length; i++) items[i] = nat;
  Value *large = value_sequence(V_ARRAY, items, length); assert(large);
  assert(vm_schema_structural_check(handles[2], large, &matches) == SCHEMA_OK && matches);
  release(large);
  large = value_sequence(V_ARRAY, items, length + 1); assert(large);
  matches = true;
  assert(vm_schema_structural_check(handles[2], large, &matches) == SCHEMA_LIMIT && !matches);
  release(large); free(items);
  size_t before = vm_schema_budget_used(budget);
  vm_schema_owner_release(owner); vm_schema_budget_close(budget);
  assert(vm_schema_structural_check(handles[6], outer, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_budget_used(budget) == before && nat->kind == V_NAT);
  release(empty); release(nested_bad); release(bad_array); release(wrong_value); release(wrong_key);
  release(outer); release(map); release(set); release(array); release(str); release(nat);
  for (size_t i = 0; i < 9; i++) vm_schema_handle_release(handles[i]);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void structural_depth_contracts(void) {
  VMSchemaType types[VM_SCHEMA_MAX_DEPTH];
  uint32_t args[VM_SCHEMA_MAX_DEPTH * 2];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  for (uint32_t i = 1; i < VM_SCHEMA_MAX_DEPTH; i++) {
    args[(i - 1) * 2] = args[(i - 1) * 2 + 1] = i - 1;
    types[i] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, (i - 1) * 2, 1};
  }
  VMSchemaInput input = {.types = types, .type_count = VM_SCHEMA_MAX_DEPTH,
                         .arguments = args, .argument_count = (VM_SCHEMA_MAX_DEPTH - 1) * 2};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaHandle *handle = NULL;
  assert(vm_schema_resolve(owner, VM_SCHEMA_MAX_DEPTH - 1, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
  Value *value = value_data(V_STR, (const uint8_t *)"x", 1); assert(value);
  for (size_t i = 1; i < VM_SCHEMA_MAX_DEPTH; i++) {
    Value *next = value_sequence(V_ARRAY, &value, 1); assert(next);
    release(value); value = next;
  }
  bool matches = false;
  assert(vm_schema_structural_check(handle, value, &matches) == SCHEMA_OK && matches);
  release(value); vm_schema_handle_release(handle); vm_schema_owner_release(owner);
  /* A compact shared schema DAG would expand exponentially if visits were
   * unbounded, even though the actual map has no entries to inspect. */
  for (size_t i = 1; i < VM_SCHEMA_MAX_DEPTH; i++) {
    types[i].target = SCHEMA_MAP; types[i].argument_count = 2;
  }
  input.type_count = 17; input.argument_count = 32;
  owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  value = value_sequence(V_MAP, NULL, 0); assert(value);
  assert(vm_schema_resolve(owner, 15, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
  assert(vm_schema_structural_check(handle, value, &matches) == SCHEMA_OK && matches);
  vm_schema_handle_release(handle);
  assert(vm_schema_resolve(owner, 16, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
  assert(vm_schema_structural_check(handle, value, &matches) == SCHEMA_LIMIT && !matches);
  release(value); vm_schema_handle_release(handle); vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void call_variant_matches(void)
{
    uint32_t binders[] = {0, 0, 1, 0}, arguments[] = {2, 2};
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE, "", "", "m", "Choice", 0, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "m", "Other", 1, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "m", "Box", 2, 0, 0, false}
    };
    VMSchemaType types[] = {
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 1, 1}
    };
    VMSchemaInput input = {records, 3, types, 5, arguments, 2, NULL, 0, binders, 4};
    VMSchemaEnum groups[] = {{0, 0, 2}, {1, 2, 1}, {2, 3, 1}};
    VMSchemaVariant options[] = {{"Wait", 0, 0}, {"Ready", 0, 0},
                                 {"OtherReady", 0, 0}, {"Empty", 0, 0}};
    VMSchemaVariants variants = {groups, 3, options, 4, NULL, 0};
    VMSchemaFunction function = {0, 3, 0, 0, 2, SCHEMA_PURE};
    VMSchemaFunctions signatures = {&function, 1, NULL, 0};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, &signatures, &variants, &status);
    VMSchemaOwner *foreign = vm_schema_owner_create_full(budget, &input, &signatures, &variants, &status);
    assert(owner && foreign);
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(owner, 0, NULL, 0, &call) == SCHEMA_OK);
    VMSchemaHandle *local = NULL, *other = NULL, *box = NULL;
    assert(vm_schema_call_resolve(call, 0, &local) == SCHEMA_OK);
    assert(vm_schema_resolve(foreign, 0, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
    assert(vm_schema_call_resolve(call, 3, &box) == SCHEMA_OK);
    Value *ready = NULL, *alien = NULL, *empty = NULL;
    assert(vm_schema_variant_create(local, 1, NULL, 0, &ready) == SCHEMA_OK);
    assert(vm_schema_variant_create(other, 1, NULL, 0, &alien) == SCHEMA_OK);
    assert(vm_schema_variant_create(box, 0, NULL, 0, &empty) == SCHEMA_OK);
    assert(ready->as.named.variant_index == 1 && !strcmp(ready->as.named.name, "Ready"));
    assert(empty->as.named.variant_index == 0 && !strcmp(empty->as.named.name, "Empty"));
    Value *copy = NULL;
    size_t work = 0;
    assert(vm_schema_snapshot_copy_work(local, true, 1, NULL, 0, &copy, &work) == SCHEMA_OK);
    assert(copy->as.named.variant_index == 1 && !strcmp(copy->as.named.name, "Ready"));
    bool copied = false;
    assert(vm_schema_variant_match(local, 0, copy, &copied) == SCHEMA_OK && !copied);
    assert(vm_schema_variant_match(local, 1, copy, &copied) == SCHEMA_OK && copied);
    release(copy);
    vm_schema_handle_release(local); /* The subject alone keeps the local handle alive. */
    size_t before = vm_schema_budget_used(budget);
    bool matches = true;
    assert(vm_schema_call_variant_match(call, 0, 0, ready, &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_call_variant_match(call, 0, 1, ready, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_call_variant_match(call, 0, 1, alien, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_call_variant_match(call, 1, 0, ready, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_call_variant_match(call, 0, 2, ready, &matches) == SCHEMA_INVALID && !matches);
    assert(vm_schema_call_variant_match(call, UINT32_MAX, 1, ready, &matches) == SCHEMA_INVALID && !matches);
    ExtendedValue wrong_kind = {.base = {.kind = V_RECORD, .extended = true}, .schema_type = value_schema(ready)};
    assert(vm_schema_call_variant_match(call, 0, 1, &wrong_kind.base, &matches) == SCHEMA_INVALID && !matches);
    /* Equivalent generic expressions can produce different handles. */
    assert(vm_schema_call_variant_match(call, 4, 0, empty, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_budget_used(budget) == before);
    vm_schema_budget_close(budget);
    assert(vm_schema_call_variant_match(call, 0, 1, ready, &matches) == SCHEMA_CLOSED && !matches);
    release(ready);
    release(alien);
    release(empty);
    vm_schema_handle_release(other);
    vm_schema_handle_release(box);
    vm_schema_call_release(call);
    vm_schema_owner_release(foreign);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void nominal_group_lifetime(void)
{
    uint32_t binders[] = {0, 0, 0};
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE, "", "", "m", "Never", 0, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "m", "Empty", 1, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "m", "Choice", 2, 0, 0, false}
    };
    VMSchemaType types[] = {
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0}
    };
    VMSchemaInput input = {records, 3, types, 3, NULL, 0, NULL, 0, binders, 3};
    VMSchemaEnum groups[] = {{0, 0, 0}, {2, 0, 1}};
    VMSchemaVariant variant = {"Ready", 0, 0};
    VMSchemaVariants variants = {groups, 2, &variant, 1, NULL, 0};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, NULL, &variants, &status);
    assert(owner && status == SCHEMA_OK);
    VMSchemaHandle *never = NULL, *empty = NULL, *choice = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &never) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &empty) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &choice) == SCHEMA_OK);
    vm_schema_owner_release(owner);
    groups[1].variant_count = 0; /* Only the owner's immutable copy remains authoritative. */
    Value *value = NULL;
    assert(vm_schema_record_create(never, NULL, 0, &value) == SCHEMA_INVALID && !value);
    assert(vm_schema_variant_create(never, 0, NULL, 0, &value) == SCHEMA_INVALID && !value);
    assert(vm_schema_record_create(empty, NULL, 0, &value) == SCHEMA_OK);
    release(value);
    assert(vm_schema_variant_create(choice, 0, NULL, 0, &value) == SCHEMA_OK);
    vm_schema_budget_close(budget);
    bool matches = false;
    assert(vm_schema_snapshot_eligible(choice));
    assert(vm_schema_variant_match(choice, 0, value, &matches) == SCHEMA_OK && matches);
    release(value);
    vm_schema_handle_release(choice);
    vm_schema_handle_release(empty);
    vm_schema_handle_release(never);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void nominal_member_values(void) {
  uint32_t binders[] = {1, 1}, args[] = {2, 3, 1, 0, 0}, payloads[] = {3, 5};
  VMSchemaRecord records[] = {
    {SCHEMA_STANDALONE, "", "", "m", "R", 0, 0, 2, false},
    {SCHEMA_STANDALONE, "", "", "m", "E", 1, 0, 0, false}
  };
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 0, 1, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 1},
    {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 3, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 4, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1}
  };
  VMSchemaField fields[] = {{"first", 2}, {"rest", 4}};
  VMSchemaEnum group = {1, 0, 2};
  VMSchemaVariant variants[] = {{"Empty", 0, 0}, {"Pair", 0, 2}};
  VMSchemaVariants table = {&group, 1, variants, 2, payloads, 2};
  VMSchemaInput input = {records, 2, types, 10, args, 5, fields, 2, binders, 2};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, NULL, &table, &status); assert(owner);
  VMSchemaHandle *record = NULL, *choice = NULL, *other = NULL;
  assert(vm_schema_resolve(owner, 6, VM_SCHEMA_CLOSED, NULL, 0, &record) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &choice) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 8, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
  Value *nat = value_size(1), *text = value_data(V_STR, (const uint8_t *)"x", 1); assert(nat && text);
  Value *numbers = value_sequence(V_ARRAY, &nat, 1), *strings = value_sequence(V_ARRAY, &text, 1);
  assert(numbers && strings);
  Value *values[] = {nat, numbers};
  size_t before = vm_schema_budget_used(budget);
  bool matches = false;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_OK && matches);
  values[0] = text;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_OK && !matches);
  values[1] = NULL;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_INVALID && !matches);
  values[0] = nat; values[1] = numbers;
  assert(vm_schema_record_fields_check(other, values, 2, &matches) == SCHEMA_OK && !matches);
  values[1] = strings;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_OK && !matches);
  values[0] = text;
  assert(vm_schema_variant_payloads_check(choice, 1, values, 2, &matches) == SCHEMA_OK && matches);
  values[1] = numbers;
  assert(vm_schema_variant_payloads_check(choice, 1, values, 2, &matches) == SCHEMA_OK && !matches);
  assert(vm_schema_variant_payloads_check(choice, 0, NULL, 0, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_variant_payloads_check(choice, 2, NULL, 0, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_record_fields_check(record, values, 1, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_variant_payloads_check(choice, 1, values, 1, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_record_fields_check(choice, NULL, 0, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_variant_payloads_check(record, 0, NULL, 0, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_record_fields_check(record, NULL, 2, &matches) == SCHEMA_INVALID && !matches);
  values[0] = NULL;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_INVALID && !matches);
  assert(vm_schema_record_fields_check(NULL, NULL, 0, NULL) == SCHEMA_INVALID);
  assert(vm_schema_budget_used(budget) == before);
  VMSchemaHandle *nested = NULL;
  assert(vm_schema_resolve(owner, 9, 0, &record, 1, &nested) == SCHEMA_OK);
  Value *raw_values[] = {nat, numbers}; char *names[] = {"first", "rest"};
  Value *raw = named_value(V_RECORD, "R", names, raw_values, 2); assert(raw);
  values[0] = raw; values[1] = numbers;
  assert(vm_schema_record_fields_check(nested, values, 2, &matches) == SCHEMA_INVALID && !matches);
  release(raw); vm_schema_handle_release(nested);
  assert(vm_schema_budget_used(budget) == before);
  /* Nominal collection schemas are supported even when empty. The first field
   * still determines whether the proposed record members match. */
  fields[0].type = 1;
  VMSchemaOwner *unsupported_owner = vm_schema_owner_create_full(budget, &input, NULL, &table, &status);
  assert(unsupported_owner);
  VMSchemaHandle *inner = NULL;
  assert(vm_schema_resolve(unsupported_owner, 6, VM_SCHEMA_CLOSED, NULL, 0, &inner) == SCHEMA_OK);
  assert(vm_schema_resolve(unsupported_owner, 9, 0, &inner, 1, &nested) == SCHEMA_OK);
  Value *empty = value_sequence(V_ARRAY, NULL, 0); assert(empty);
  values[0] = text; values[1] = empty;
  assert(vm_schema_record_fields_check(nested, values, 2, &matches) == SCHEMA_OK && !matches);
  values[0] = nat;
  assert(vm_schema_record_fields_check(nested, values, 2, &matches) == SCHEMA_OK && matches);
  release(empty); vm_schema_handle_release(nested); vm_schema_handle_release(inner);
  vm_schema_owner_release(unsupported_owner); fields[0].type = 2;
  assert(vm_schema_budget_used(budget) == before);
  size_t length = VM_SCHEMA_MAX_VALUE_WORK - 5;
  Value **items = calloc(length + 1, sizeof(*items)); assert(items);
  for (size_t i = 0; i <= length; i++) items[i] = nat;
  values[0] = nat; values[1] = value_sequence(V_ARRAY, items, length); assert(values[1]);
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_OK && matches);
  release(values[1]); values[1] = value_sequence(V_ARRAY, items, length + 1); assert(values[1]);
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_LIMIT && !matches);
  assert(vm_schema_budget_used(budget) == before);
  release(values[1]); free(items);
  vm_schema_budget_close(budget);
  assert(vm_schema_variant_payloads_check(choice, 0, NULL, 0, &matches) == SCHEMA_CLOSED && !matches);
  values[1] = numbers;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_CLOSED && !matches);
  assert(vm_schema_budget_used(budget) == before && nat->kind == V_NAT);
  release(numbers); release(strings); release(nat); release(text);
  vm_schema_handle_release(record); vm_schema_handle_release(choice); vm_schema_handle_release(other);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  /* The roots fit exactly; resolving a later Array member must roll back after
   * the earlier parameter member was accepted without allocating. */
  budget = vm_schema_budget_create(before); assert(budget);
  owner = vm_schema_owner_create_full(budget, &input, NULL, &table, &status); assert(owner);
  assert(vm_schema_resolve(owner, 6, VM_SCHEMA_CLOSED, NULL, 0, &record) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &choice) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 8, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
  assert(vm_schema_budget_used(budget) == before);
  nat = value_size(1); text = value_data(V_STR, (const uint8_t *)"x", 1); assert(nat && text);
  numbers = value_sequence(V_ARRAY, &nat, 1); strings = value_sequence(V_ARRAY, &text, 1);
  assert(numbers && strings);
  values[0] = nat; values[1] = numbers;
  matches = true;
  assert(vm_schema_record_fields_check(record, values, 2, &matches) == SCHEMA_LIMIT && !matches);
  values[0] = text; values[1] = strings;
  assert(vm_schema_variant_payloads_check(choice, 1, values, 2, &matches) == SCHEMA_LIMIT && !matches);
  assert(vm_schema_budget_used(budget) == before);
  release(numbers); release(strings); release(nat); release(text);
  vm_schema_handle_release(record); vm_schema_handle_release(choice); vm_schema_handle_release(other);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void nominal_member_aggregate_work(void) {
  /* Each independently resolved 64-argument identity fits the comparison limit.
   * Repeating it across fields must consume one shared construction allowance,
   * even when every field borrows the same immutable value. Composite arguments
   * remain independently allocated even when their core leaves share handles. */
  enum { WIDTH = 64, FIELDS = 31, LEAF = WIDTH + 1 };
  uint32_t binders[] = {WIDTH, 0, 0, 0}, arguments[WIDTH + 1], payloads[61];
  VMSchemaRecord records[] = {
    {SCHEMA_STANDALONE, "", "", "m", "Leaf", 0, 0, 0, false},
    {SCHEMA_STANDALONE, "", "", "m", "Fits", 1, 0, FIELDS - 1, false},
    {SCHEMA_STANDALONE, "", "", "m", "Exceeds", 2, 0, FIELDS, false},
    {SCHEMA_STANDALONE, "", "", "m", "Choice", 3, 0, 0, false}
  };
  VMSchemaType types[WIDTH + 6];
  VMSchemaField fields[FIELDS]; char names[FIELDS][12];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
  arguments[0] = 0;
  for (size_t i = 0; i < WIDTH; i++) {
    types[i + 1] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1};
    arguments[i + 1] = (uint32_t)i + 1;
  }
  types[LEAF] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, WIDTH};
  for (size_t i = 1; i < 4; i++)
    types[LEAF + i] = (VMSchemaType){SCHEMA_NOMINAL, (uint32_t)i, VM_SCHEMA_CLOSED, 0, 0};
  /* A distinct value expression keeps member comparison work independent of sharing. */
  types[LEAF + 4] = types[LEAF];
  for (size_t i = 0; i < FIELDS; i++) {
    snprintf(names[i], sizeof(names[i]), "field%zu", i);
    fields[i] = (VMSchemaField){names[i], LEAF};
  }
  for (size_t i = 0; i < 61; i++) payloads[i] = LEAF;
  VMSchemaInput input = {records, 4, types, WIDTH + 6, arguments, WIDTH + 1, fields, FIELDS, binders, 4};
  VMSchemaEnum group = {3, 0, 2};
  VMSchemaVariant variants[] = {{"Fits", 0, FIELDS - 1}, {"Exceeds", FIELDS - 1, FIELDS}};
  VMSchemaVariants choices = {&group, 1, variants, 2, payloads, 61};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, NULL, &choices, &status); assert(owner);
  VMSchemaHandle *leaf = NULL, *fits = NULL, *exceeds = NULL, *choice = NULL;
  assert(vm_schema_resolve(owner, LEAF + 4, VM_SCHEMA_CLOSED, NULL, 0, &leaf) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, LEAF + 1, VM_SCHEMA_CLOSED, NULL, 0, &fits) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, LEAF + 2, VM_SCHEMA_CLOSED, NULL, 0, &exceeds) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, LEAF + 3, VM_SCHEMA_CLOSED, NULL, 0, &choice) == SCHEMA_OK);
  Value *value = NULL, *output = NULL, *values[FIELDS];
  assert(vm_schema_record_create(leaf, NULL, 0, &value) == SCHEMA_OK);
  for (size_t i = 0; i < FIELDS; i++) values[i] = value;
  bool matches = false;
  size_t before = vm_schema_budget_used(budget);
  for (size_t i = 0; i < FIELDS; i++) {
    VMSchemaHandle *member = NULL;
    assert(vm_schema_record_field(exceeds, i, &member) == SCHEMA_OK);
    assert(vm_schema_runtime_check(member, value, &matches) == SCHEMA_OK && matches);
    vm_schema_handle_release(member);
  }
  assert(vm_schema_record_fields_check(fits, values, FIELDS - 1, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_record_fields_check(exceeds, values, FIELDS, &matches) == SCHEMA_LIMIT && !matches);
  assert(vm_schema_variant_payloads_check(choice, 0, values, FIELDS - 1, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_variant_payloads_check(choice, 1, values, FIELDS, &matches) == SCHEMA_LIMIT && !matches);
  assert(vm_schema_record_create(exceeds, values, FIELDS, &output) == SCHEMA_LIMIT && !output);
  assert(vm_schema_budget_used(budget) == before && value->refs == 1);
  assert(vm_schema_record_create(fits, values, FIELDS - 1, &output) == SCHEMA_OK);
  release(output); assert(vm_schema_budget_used(budget) == before && value->refs == 1);
  release(value);
  vm_schema_handle_release(leaf); vm_schema_handle_release(fits);
  vm_schema_handle_release(exceeds); vm_schema_handle_release(choice);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void conversion_limits(void) {
  uint32_t binder = 1, args[] = {0, 1, 2};
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "m", "Pair", 0, 0, 2, false};
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_PARAMETER, 0, 0, 0, 0},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 1}
  };
  VMSchemaField fields[] = {{"first", 2}, {"second", 2}};
  VMSchemaInput input = {&record, 1, types, 6, args, 3, fields, 2, &binder, 1};
  size_t exact = 0;
  for (size_t pass = 0; pass < 2; pass++) {
    VMSchemaBudget *budget = vm_schema_budget_create(pass ? exact : SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    VMSchemaHandle *from = NULL, *to = NULL;
    assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &from) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &to) == SCHEMA_OK);
    Value *number = value_size(1), *value = NULL, *out = NULL; assert(number);
    Value *members[] = {number, number};
    assert(vm_schema_record_create(from, members, 2, &value) == SCHEMA_OK);
    exact = vm_schema_budget_used(budget);
    assert(vm_schema_convert(from, to, value, &out) == (pass ? SCHEMA_LIMIT : SCHEMA_OK));
    if (pass) assert(!out); else { assert(out && out != value); release(out); out = NULL; }
    assert(vm_schema_budget_used(budget) == exact && value->refs == 1 && number->refs == 3);
    vm_schema_budget_close(budget);
    assert(vm_schema_convert(from, from, value, &out) == SCHEMA_CLOSED && !out);
    release(value); release(number); vm_schema_handle_release(from); vm_schema_handle_release(to);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  }
  /* A small aliased DAG has exponentially many logical field visits. Partial
   * converted records must be discarded when the shared work allowance ends. */
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaHandle *from = NULL, *to = NULL;
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &from) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &to) == SCHEMA_OK);
  Value *value = value_size(1), *out = NULL; assert(value);
  for (size_t i = 0; i < 14; i++) {
    VMSchemaHandle *next_from = NULL, *next_to = NULL;
    assert(vm_schema_resolve(owner, 5, 0, &from, 1, &next_from) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 5, 0, &to, 1, &next_to) == SCHEMA_OK);
    Value *members[] = {value, value}, *next = NULL;
    assert(vm_schema_record_create(next_from, members, 2, &next) == SCHEMA_OK);
    release(value); value = next;
    vm_schema_handle_release(from); vm_schema_handle_release(to); from = next_from; to = next_to;
  }
  size_t before = vm_schema_budget_used(budget);
  assert(vm_schema_convert(from, to, value, &out) == SCHEMA_LIMIT && !out);
  assert(vm_schema_budget_used(budget) == before && value->refs == 1);
  release(value); vm_schema_handle_release(from); vm_schema_handle_release(to); vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void conversion_stored_depth(void) {
  enum { N = 32, END = 2 + N * 3 };
  VMSchemaRecord records[N]; VMSchemaField fields[N]; VMSchemaType types[END + 1];
  uint32_t binders[N], args[N * 2 + 1]; char names[N][12];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
  types[1] = (VMSchemaType){SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0};
  for (size_t i = 0; i < N; i++) {
    snprintf(names[i], sizeof(names[i]), "R%zu", i); binders[i] = 1;
    records[i] = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "m", names[i], (uint32_t)i, (uint32_t)i, 1, false};
    uint32_t p = 2 + (uint32_t)i * 3;
    types[p] = (VMSchemaType){SCHEMA_PARAMETER, 0, (uint32_t)i, 0, 0};
    types[p+1] = (VMSchemaType){SCHEMA_NOMINAL, (uint32_t)(i+1 == N ? i : i+1), VM_SCHEMA_CLOSED, (uint32_t)i*2, 1};
    types[p+2] = (VMSchemaType){SCHEMA_NOMINAL, (uint32_t)i, VM_SCHEMA_CLOSED, (uint32_t)i*2+1, 1};
    args[2*i] = p; args[2*i+1] = 0;
    fields[i] = (VMSchemaField){"value", i+1 == N ? p : p+1};
  }
  args[N*2] = 1; types[END] = (VMSchemaType){SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, N*2, 1};
  VMSchemaInput input = {records,N,types,END+1,args,N*2+1,fields,N,binders,N};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget); VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget,&input,&status); assert(owner);
  Value *value = value_size(1), *out = NULL; assert(value);
  for (size_t i = N; i-- > 0;) {
    VMSchemaHandle *type = NULL; Value *next = NULL;
    assert(vm_schema_resolve(owner, (uint32_t)(4+i*3), VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
    assert(vm_schema_record_create(type, &value, 1, &next) == SCHEMA_OK);
    vm_schema_handle_release(type); release(value); value = next;
  }
  VMSchemaHandle *target = NULL, *child = NULL;
  assert(vm_schema_resolve(owner, END, VM_SCHEMA_CLOSED, NULL, 0, &target) == SCHEMA_OK);
  assert(vm_schema_record_field(target, 0, &child) == SCHEMA_OK);
  size_t before = vm_schema_budget_used(budget);
  Value *inner = value->as.named.values[0];
  assert(vm_schema_convert(value_schema(inner), child, inner, &out) == SCHEMA_OK); release(out); out = NULL;
  assert(vm_schema_convert(value_schema(value), target, value, &out) == SCHEMA_LIMIT && !out);
  assert(vm_schema_budget_used(budget) == before && value->refs == 1 && inner->refs == 1);
  release(value); vm_schema_handle_release(target); vm_schema_handle_release(child); vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void typed_collection_values(void) {
  uint32_t binder = 1, args[] = {0,1,3,4,3,0,4,1,3,4};
  VMSchemaRecord record = {SCHEMA_STANDALONE,"","","m","Box",0,0,1, false};
  VMSchemaField field = {"value",2};
  VMSchemaType types[] = {
    {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
    {SCHEMA_CORE,SCHEMA_INT,VM_SCHEMA_CLOSED,0,0},
    {SCHEMA_PARAMETER,0,0,0,0},
    {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,1},
    {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,1,1},
    {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,2,1},
    {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,3,1},
    {SCHEMA_COLLECTION,SCHEMA_MAP,VM_SCHEMA_CLOSED,4,2},
    {SCHEMA_COLLECTION,SCHEMA_MAP,VM_SCHEMA_CLOSED,6,2},
    {SCHEMA_COLLECTION,SCHEMA_SET,VM_SCHEMA_CLOSED,8,1},
    {SCHEMA_COLLECTION,SCHEMA_SET,VM_SCHEMA_CLOSED,9,1}
  };
  VMSchemaInput input = {&record,1,types,11,args,10,&field,1,&binder,1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget,&input,&status); assert(owner);
  VMSchemaHandle *handles[11] = {0};
  for (size_t i = 0; i < 11; i++) if (i != 2)
    assert(vm_schema_resolve(owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&handles[i]) == SCHEMA_OK);
  Value *number = value_size(7), *box = NULL; assert(number);
  assert(vm_schema_record_create(handles[3],&number,1,&box) == SCHEMA_OK);
  char *names[] = {"value"};
  Value *raw = named_value(V_RECORD,"Box",names,&number,1); assert(raw);
  Value *items[] = {box,number};
  for (size_t i = 5; i < 11; i += 2) {
    ValueKind kind = i == 5 ? V_ARRAY : i == 7 ? V_MAP : V_SET;
    size_t count = kind == V_MAP ? 2 : 1;
    Value *value = value_sequence(kind,items,count), *converted = NULL; assert(value);
    bool matches = false;
    size_t before = vm_schema_budget_used(budget);
    assert(vm_schema_runtime_check(handles[i],value,&matches) == SCHEMA_OK && matches);
    assert(vm_schema_convert(handles[i],handles[i+1],value,&converted) == SCHEMA_OK && converted != value);
    assert(value_equal(value,converted) == VALUE_EQUAL);
    Value *child = converted->as.sequence.items[0];
    assert(child != box && child->as.named.values[0] == number && number->kind == V_NAT);
    assert(vm_schema_runtime_check(handles[4],child,&matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(handles[i+1],converted,&matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(handles[i],converted,&matches) == SCHEMA_OK && !matches);
    if (kind != V_ARRAY) assert(value_collection_find(converted,box) == 0);
    Value *out = NULL;
    assert(vm_schema_convert(handles[i+1],handles[i],converted,&out) == SCHEMA_INVALID && !out);
    release(converted); assert(vm_schema_budget_used(budget) == before);
    Value *bad_items[] = {raw,number}, *bad = value_sequence(kind,bad_items,count); assert(bad);
    assert(vm_schema_runtime_check(handles[i],bad,&matches) == SCHEMA_OK && !matches);
    assert(vm_schema_convert(handles[i],handles[i+1],bad,&out) == SCHEMA_INVALID && !out);
    release(bad);
    Value *empty = value_sequence(kind,NULL,0); assert(empty);
    assert(vm_schema_runtime_check(handles[i],empty,&matches) == SCHEMA_OK && matches);
    assert(vm_schema_convert(handles[i],handles[i+1],empty,&out) == SCHEMA_OK);
    assert(out && !out->as.sequence.count); release(out); release(empty); release(value);
  }
  /* Repeated aliases count as repeated visits even though the data is shared. */
  Value **many = calloc(VM_SCHEMA_MAX_VALUE_WORK,sizeof(*many)); assert(many);
  for (size_t i = 0; i < VM_SCHEMA_MAX_VALUE_WORK; i++) many[i] = box;
  Value *large = value_sequence(V_ARRAY,many,VM_SCHEMA_MAX_VALUE_WORK), *out = NULL; assert(large); free(many);
  size_t before = vm_schema_budget_used(budget); bool matches = true;
  assert(vm_schema_runtime_check(handles[5],large,&matches) == SCHEMA_LIMIT && !matches);
  assert(vm_schema_convert(handles[5],handles[6],large,&out) == SCHEMA_LIMIT && !out);
  assert(vm_schema_budget_used(budget) == before); release(large);
  vm_schema_budget_close(budget);
  Value *array = value_sequence(V_ARRAY,&box,1); assert(array);
  assert(vm_schema_runtime_check(handles[5],array,&matches) == SCHEMA_OK && matches);
  assert(vm_schema_convert(handles[5],handles[6],array,&out) == SCHEMA_CLOSED && !out);
  release(array); release(raw); release(box); release(number);
  for (size_t i = 0; i < 11; i++) vm_schema_handle_release(handles[i]);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}


static void endpoint_profile_async_boundary(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_BOOL, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t argument = 0, binder = 0;
    VMSchemaInput input = {.types = types, .type_count = 1, .binders = &binder, .binder_count = 1};
    VMSchemaFunction contract = {0, 0, 0, 0, 0, SCHEMA_PURE};
    VMSchemaFunctions contracts = {&contract, 1, NULL, 0};
    Instruction code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}}, {.op = OP_RETURN}};
    Function function = {.name = "main", .pure = true, .ins = code, .ins_count = 2};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &contracts, &status);
    assert(owner);
    Program program = {.functions = &function, .count = 1, .schema_owner = owner, .typed_version = 10};
    const char *error = NULL;
    assert(verify(&program, &error) && program.verified_typed);
    vm_schema_owner_release(owner);
    /* Only an unused descriptor is added; the executable function is unchanged. */
    input.type_count = 2; input.arguments = &argument; input.argument_count = 1;
    owner = vm_schema_owner_create_with_functions(budget, &input, &contracts, &status);
    assert(owner);
    program.schema_owner = owner;
    assert(verify(&program, &error) && program.verified_typed);
    /* Other async native operations remain outside this profile. */
    code[0] = (Instruction){.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1};
    assert(!verify(&program, &error) && !program.verified_typed);
    assert(error && !strcmp(error, "unsupported typed execution profile"));
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void endpoint_descriptors(void)
{
    /* A literal schema section: Str then Endpoint[Str], no declarations. */
    const uint8_t wire[] = {
        0,0,0,0, 0,0,0,2, 0,0,0,1, 0,0,0,0, 0,0,0,0,
        0, 0,0,0,5, 255,255,255,255, 0,0,0,0, 0,0,0,0,
        4, 0,0,0,0, 255,255,255,255, 0,0,0,0, 0,0,0,1,
        0,0,0,0
    };
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaOwner *owner = NULL;
    assert(decode_schema(wire, sizeof(wire), budget, &owner) == SCHEMA_OK);
    for (size_t n = 0; n < sizeof(wire); n++) wire_rejected(budget, wire, n, SCHEMA_INVALID);
    uint8_t bad[sizeof(wire)];
    const size_t positions[] = {41, 45, 49, 53, 57};
    for (size_t i = 0; i < sizeof(positions)/sizeof(positions[0]); i++) {
        memcpy(bad, wire, sizeof(wire)); bad[positions[i]] ^= 2;
        wire_rejected(budget, bad, sizeof(bad), SCHEMA_INVALID);
    }
    VMSchemaHandle *type = NULL, *text = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &text) == SCHEMA_OK);
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
    Value *endpoint = NULL;
    assert(vm_schema_endpoint_create(type, 1, 1, 0, &endpoint) == SCHEMA_OK);
    bool matches = false;
    assert(vm_schema_runtime_check(type, endpoint, &matches) == SCHEMA_OK && matches);
    Value *raw = value_new(V_WORKER_ENDPOINT); assert(raw);
    assert(vm_schema_runtime_check(type, raw, &matches) == SCHEMA_OK && !matches);
    VMSchemaOwner *other = NULL;
    assert(decode_schema(wire, sizeof(wire), budget, &other) == SCHEMA_OK);
    VMSchemaHandle *foreign = NULL;
    assert(vm_schema_resolve(other, 1, VM_SCHEMA_CLOSED, NULL, 0, &foreign) == SCHEMA_OK);
    assert(vm_schema_runtime_check(foreign, endpoint, &matches) == SCHEMA_OK && !matches);
    Value *copy = (Value *)1;
    assert(vm_schema_convert(type, type, endpoint, &copy) == SCHEMA_OK && copy == endpoint);
    release(copy);
    assert(vm_schema_convert(type, foreign, endpoint, &copy) == SCHEMA_INVALID && !copy);
    /* Endpoint payloads are invariant even when their scalar types can widen. */
    VMSchemaType invariant_types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 1, 1}};
    uint32_t invariant_arguments[] = {0, 1};
    VMSchemaInput invariant_input = {NULL, 0, invariant_types, 4, invariant_arguments, 2, NULL, 0, NULL, 0};
    VMSchemaStatus status;
    VMSchemaOwner *invariant_owner = vm_schema_owner_create(budget, &invariant_input, &status);
    assert(invariant_owner);
    VMSchemaHandle *natural_endpoint = NULL, *integer_endpoint = NULL;
    assert(vm_schema_resolve(invariant_owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &natural_endpoint) == SCHEMA_OK);
    assert(vm_schema_resolve(invariant_owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &integer_endpoint) == SCHEMA_OK);
    Value *natural = NULL;
    assert(vm_schema_endpoint_create(natural_endpoint, 1, 1, 0, &natural) == SCHEMA_OK);
    assert(vm_schema_convert(natural_endpoint, integer_endpoint, natural, &copy) == SCHEMA_INVALID && !copy);
    release(natural); vm_schema_handle_release(natural_endpoint); vm_schema_handle_release(integer_endpoint);
    vm_schema_owner_release(invariant_owner);
    assert(vm_schema_endpoint_create(text, 1, 1, 0, &copy) == SCHEMA_INVALID && !copy);
    assert(vm_schema_endpoint_create(type, 0, 1, 0, &copy) == SCHEMA_INVALID && !copy);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(4096, 16, 128); assert(snapshots);
    assert(vm_snapshot_create(snapshots, type, endpoint, &copy) == SNAPSHOT_INVALID && !copy);
    assert(!vm_snapshot_budget_used(snapshots)); vm_snapshot_budget_release(snapshots);
    char *params[] = {"endpoint"};
    Instruction instructions[] = {{.op = OP_LOAD, .name = "endpoint"},
        {.op = OP_AWAIT_CALL, .name = "worker_receive_async", .arity = 1}, {.op = OP_RETURN}};
    Function function = {.name = "receive", .is_async = true, .params = params,
        .param_count = 1, .ins = instructions, .ins_count = 3};
    Program program = {.functions = &function, .count = 1};
    VM vm = {.program = &program}; const char *error = NULL;
    VMExecution *execution = vm_execution_create_async(&vm, &function, &endpoint, NULL, NULL, &error);
    assert(execution && !error);
    assert(vm_execution_advance(execution, 100) == VM_TRAPPED);
    assert(vm.error && !strcmp(vm.error, "VM trap: invalid worker operation arguments"));
    vm_execution_destroy(execution);
    release(raw); vm_schema_handle_release(foreign); vm_schema_owner_release(other);
    vm_schema_budget_close(budget);
    assert(vm_schema_endpoint_create(type, 1, 1, 0, &copy) == SCHEMA_CLOSED && !copy);
    vm_schema_handle_release(text); vm_schema_handle_release(type); vm_schema_owner_release(owner);
    assert(vm_schema_budget_used(budget) > 0);
    release(endpoint);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void workspace_owner_sizes(void)
{
    size_t declarations = VM_SCHEMA_MAX_DECLARATIONS, count = VM_SCHEMA_MAX_TYPES;
    VMSchemaRecord *records = calloc(declarations, sizeof(*records));
    VMSchemaType *types = calloc(count, sizeof(*types));
    uint32_t *binders = calloc(declarations, sizeof(*binders));
    char (*names)[24] = calloc(declarations, sizeof(*names));
    assert(records && types && binders && names);
    for (size_t i = 0; i < declarations; i++) {
        snprintf(names[i], sizeof(names[i]), "Record%zu", i);
        records[i] = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "workspace.panack", names[i], (uint32_t)i, 0, 0, false};
    }
    for (size_t i = 0; i < count; i++) types[i] = (VMSchemaType){SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
    binders[0] = 1;
    types[1] = (VMSchemaType){SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, VM_SCHEMA_CLOSED, 0, 0};
    types[count - 4] = (VMSchemaType){SCHEMA_PARAMETER, 0, 0, 0, 0};
    types[count - 3] = (VMSchemaType){SCHEMA_GUARD, (uint32_t)(declarations - 1), VM_SCHEMA_CLOSED, 0, 0};
    types[count - 2] = (VMSchemaType){SCHEMA_NOMINAL, (uint32_t)(declarations - 2), VM_SCHEMA_CLOSED, 0, 0};
    types[count - 1] = (VMSchemaType){SCHEMA_NOMINAL, (uint32_t)(declarations - 3), VM_SCHEMA_CLOSED, 0, 0};
    VMSchemaField fields[] = {{"guarded", (uint32_t)(count - 3)}, {"resource", 1}};
    records[declarations - 2].field_count = 1;
    records[declarations - 3].field_start = 1;
    records[declarations - 3].field_count = 1;
    VMSchemaGuard guard = {(uint32_t)(declarations - 1), 0, 0, 3};
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""},
        {GUARD_NAT_LITERAL, 0, 0, "7"}, {GUARD_TERM_EQ, 0, 1, ""}};
    VMSchemaGuards guards = {&guard, 1, nodes, 3};
    VMSchemaInput input = {records, declarations, types, count, NULL, 0, fields, 2, binders, declarations};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *large = vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status);
    assert(large && status == SCHEMA_OK);
    VMSchemaType scalar = {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
    VMSchemaInput small_input = {.types = &scalar, .type_count = 1};
    VMSchemaOwner *small = vm_schema_owner_create(budget, &small_input, &status); assert(small);
    size_t baseline = vm_schema_budget_used(budget);
    Value *seven = value_size(7), *eight = value_size(8); assert(seven && eight);
    for (size_t iteration = 0; iteration < 4; iteration++) {
        VMSchemaHandle *allowed = NULL, *blocked = NULL, *refinement = NULL, *other = NULL, *failed = NULL;
        assert(vm_schema_resolve(large, (uint32_t)(count - 2), VM_SCHEMA_CLOSED, NULL, 0, &allowed) == SCHEMA_OK);
        assert(vm_schema_resolve(large, (uint32_t)(count - 1), VM_SCHEMA_CLOSED, NULL, 0, &blocked) == SCHEMA_OK);
        assert(vm_schema_snapshot_eligible(allowed) && !vm_schema_snapshot_eligible(blocked));
        assert(vm_schema_resolve(large, (uint32_t)(count - 3), VM_SCHEMA_CLOSED, NULL, 0, &refinement) == SCHEMA_OK);
        bool matches = false;
        assert(vm_schema_runtime_check(refinement, seven, &matches) == SCHEMA_OK && matches);
        assert(vm_schema_runtime_check(refinement, eight, &matches) == SCHEMA_OK && !matches);
        assert(vm_schema_handle_equal(allowed, blocked, &matches) == SCHEMA_OK && !matches);
        assert(vm_schema_resolve(large, (uint32_t)(count - 4), VM_SCHEMA_CLOSED, NULL, 0, &failed) == SCHEMA_INVALID && !failed);
        assert(vm_schema_resolve(small, 0, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
        assert(vm_schema_snapshot_eligible(other));
        assert(vm_schema_snapshot_eligible(allowed) && !vm_schema_snapshot_eligible(blocked));
        vm_schema_handle_release(other); vm_schema_handle_release(refinement);
        vm_schema_handle_release(blocked); vm_schema_handle_release(allowed);
        assert(vm_schema_budget_used(budget) == baseline);
    }
    release(seven); release(eight);
    vm_schema_owner_release(small); vm_schema_owner_release(large);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    free(names); free(binders); free(types); free(records);
}

static void resolution_workspace_reuse(void)
{
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "workspace.panack", "AboveTwo", 0, 0, 0, false};
    uint32_t binders[] = {0, 1}, arguments[] = {0, 1};

    enum { parameter_index = 8192 / sizeof(VMSchemaHandle *), base_index, map_index, type_count };

    VMSchemaType types[type_count];
    for (size_t i = 0; i < type_count; i++) {
        types[i] = (VMSchemaType){SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0};
    }
    types[0] = (VMSchemaType){SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0};
    types[parameter_index] = (VMSchemaType){SCHEMA_PARAMETER, 0, 1, 0, 0};
    types[base_index] = (VMSchemaType){SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
    types[map_index] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_MAP, VM_SCHEMA_CLOSED, 0, 2};
    arguments[1] = parameter_index;
    /* The guard's scalar base points forward; the map reaches it before the
     * parameter whose missing binder must roll back that successful prefix. */
    VMSchemaGuard guard = {0, base_index, 0, 4};
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""},
                                 {GUARD_DIV, 0, 0, "2"},
                                 {GUARD_NAT_LITERAL, 0, 0, "1"},
                                 {GUARD_TERM_GT, 1, 2, ""}};
    VMSchemaGuards guards = {&guard, 1, nodes, 4};
    VMSchemaInput input = {&record, 1, types, type_count, arguments, 2, NULL, 0, binders, 2};
    VMSchemaInput scalar_input = {.types = &types[2], .type_count = 1};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner =
        vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status);
    assert(owner && status == SCHEMA_OK);
    VMSchemaOwner *other = vm_schema_owner_create(budget, &scalar_input, &status);
    assert(other && status == SCHEMA_OK);
    size_t baseline = vm_schema_budget_used(budget);
    Value *three = value_size(3), *zero = value_size(0);
    assert(three && zero);
    for (size_t iteration = 0; iteration < 4; iteration++) {
        VMSchemaHandle *scalar = NULL, *foreign = NULL, *refinement = NULL, *map = NULL;
        VMSchemaHandle *failed = NULL, *parameter = NULL;
        assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &scalar) == SCHEMA_OK);
        assert(vm_schema_resolve(other, 0, VM_SCHEMA_CLOSED, NULL, 0, &foreign) == SCHEMA_OK);
        assert(vm_schema_snapshot_eligible(foreign));
        size_t before = vm_schema_budget_used(budget);
        assert(vm_schema_resolve(owner, map_index, VM_SCHEMA_CLOSED, NULL, 0, &failed) ==
                   SCHEMA_INVALID &&
               !failed);
        assert(vm_schema_budget_used(budget) == before);
        assert(vm_schema_resolve(owner, parameter_index, 1, &scalar, 1, &parameter) == SCHEMA_OK &&
               parameter == scalar);
        assert(vm_schema_resolve(owner, parameter_index, 1, &foreign, 1, &failed) ==
                   SCHEMA_INVALID &&
               !failed);
        assert(vm_schema_resolve(owner, map_index, 1, &scalar, 1, &map) == SCHEMA_OK);
        assert(vm_schema_snapshot_eligible(map));
        assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &refinement) == SCHEMA_OK);
        bool matches = false;
        assert(vm_schema_runtime_check(refinement, zero, &matches) == SCHEMA_OK && !matches);
        /* Positive rational products write arithmetic scratch over the unresolved
         * parameter slot, 8192 bytes into resolved[]. No schema operation
         * may clear that stale slot before rollback skips the failed suffix. */
        assert(vm_schema_runtime_check(refinement, three, &matches) == SCHEMA_OK && matches);
        before = vm_schema_budget_used(budget);
        assert(vm_schema_resolve(owner, map_index, VM_SCHEMA_CLOSED, NULL, 0, &failed) ==
                   SCHEMA_INVALID &&
               !failed);
        assert(vm_schema_budget_used(budget) == before);
        vm_schema_handle_release(map);
        map = NULL;
        assert(vm_schema_resolve(owner, map_index, 1, &scalar, 1, &map) == SCHEMA_OK);
        assert(vm_schema_handle_argument(map, 1) == scalar);
        vm_schema_handle_release(refinement);
        vm_schema_handle_release(map);
        vm_schema_handle_release(parameter);
        vm_schema_handle_release(foreign);
        vm_schema_handle_release(scalar);
        assert(vm_schema_budget_used(budget) == baseline);
    }
    release(three);
    release(zero);
    vm_schema_owner_release(other);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void shared_core_handles(void) {
  enum { CORE_COUNT = SCHEMA_VOID + 1, ARRAY_EXPRESSION = CORE_COUNT * 2 };
  VMSchemaType types[ARRAY_EXPRESSION + 1];
  for (uint32_t target = 0; target < CORE_COUNT; target++) {
    types[target * 2] = (VMSchemaType){SCHEMA_CORE, target, VM_SCHEMA_CLOSED, 0, 0};
    types[target * 2 + 1] = types[target * 2];
  }
  types[ARRAY_EXPRESSION] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1};
  uint32_t argument = 0, binders[] = {0, 1};
  VMSchemaInput input = {NULL, 0, types, ARRAY_EXPRESSION + 1, &argument, 1, NULL, 0, binders, 2};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  VMSchemaOwner *foreign = vm_schema_owner_create(budget, &input, &status); assert(foreign);
  size_t owner_charge = vm_schema_owner_charge(owner), handle_charge = 0;
  VMSchemaHandle *handles[CORE_COUNT] = {0}, *again = NULL, *other = NULL, *array = NULL;
  for (uint32_t target = 0; target < CORE_COUNT; target++) {
    size_t before = vm_schema_budget_used(budget);
    assert(vm_schema_resolve(owner, target * 2, VM_SCHEMA_CLOSED, NULL, 0, &handles[target]) == SCHEMA_OK);
    if (!target) handle_charge = vm_schema_budget_used(budget) - before;
    assert(handle_charge && vm_schema_budget_used(budget) == before + handle_charge);
    assert(vm_schema_handle_kind(handles[target]) == SCHEMA_CORE);
    assert(vm_schema_handle_target(handles[target]) == target);
    bool matches = target != SCHEMA_VOID;
    assert(vm_schema_structural_check(handles[target], value_void(), &matches) == SCHEMA_OK);
    assert(matches == (target == SCHEMA_VOID));
    assert(vm_schema_resolve(owner, target * 2 + 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK);
    assert(again == handles[target] && vm_schema_budget_used(budget) == before + handle_charge);
    vm_schema_handle_release(again);
    assert(vm_schema_resolve(foreign, target * 2, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK);
    assert(other != handles[target] && vm_schema_handle_owner(other) == foreign);
    /* A live cache entry must not bypass generic argument or binder checks. */
    assert(vm_schema_resolve(owner, target * 2, 1, &other, 1, &again) == SCHEMA_INVALID && !again);
    assert(vm_schema_resolve(owner, target * 2, 2, NULL, 0, &again) == SCHEMA_INVALID && !again);
    assert(vm_schema_resolve(owner, target * 2, VM_SCHEMA_CLOSED, &handles[target], 1, &again) == SCHEMA_INVALID && !again);
    assert(vm_schema_resolve(owner, target * 2, 1, &handles[target], 1, &again) == SCHEMA_OK && again == handles[target]);
    vm_schema_handle_release(again); vm_schema_handle_release(other);
    assert(vm_schema_budget_used(budget) == before + handle_charge);
  }
  vm_schema_owner_release(foreign);
  for (size_t target = 1; target < CORE_COUNT; target++) vm_schema_handle_release(handles[target]);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
  assert(vm_schema_resolve(owner, ARRAY_EXPRESSION, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_OK);
  assert(vm_schema_handle_argument(array, 0) == handles[0]);
  vm_schema_handle_release(handles[0]);
  vm_schema_handle_release(array); /* The child's last reference is drained iteratively. */
  assert(vm_schema_budget_used(budget) == owner_charge);
  assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
  vm_schema_owner_release(owner); /* The handle alone retains the owner. */
  assert(vm_schema_handle_target(again) == SCHEMA_NAT);
  vm_schema_budget_close(budget);
  assert(vm_schema_resolve(vm_schema_handle_owner(again), 0, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_CLOSED && !other);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
  vm_schema_handle_release(again);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);

  for (size_t shortfall = 0; shortfall < 2; shortfall++) {
    budget = vm_schema_budget_create(owner_charge + handle_charge - shortfall); assert(budget);
    owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    for (uint32_t target = 0; target < CORE_COUNT; target++) {
      status = vm_schema_resolve(owner, target * 2, VM_SCHEMA_CLOSED, NULL, 0, &again);
      if (shortfall) {
        assert(status == SCHEMA_LIMIT && !again && vm_schema_budget_used(budget) == owner_charge);
      } else {
        assert(status == SCHEMA_OK && again);
        assert(vm_schema_resolve(owner, target * 2 + 1, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK && other == again);
        assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
        vm_schema_handle_release(other); vm_schema_handle_release(again);
        assert(vm_schema_budget_used(budget) == owner_charge);
      }
    }
    if (!shortfall) {
      /* The child fits, but its parent fails. Rollback clears the weak slot,
       * so repeated failure and a following leaf resolution remain safe. */
      for (size_t retry = 0; retry < 2; retry++) {
        assert(vm_schema_resolve(owner, ARRAY_EXPRESSION, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_LIMIT && !array);
        assert(vm_schema_budget_used(budget) == owner_charge);
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK);
        assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
        vm_schema_handle_release(again);
        assert(vm_schema_budget_used(budget) == owner_charge);
      }
    }
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  }
}

static void shared_nominal_handles(void) {
  VMSchemaRecord records[] = {
    {SCHEMA_STANDALONE, "", "", "main.panack", "First", 0, 0, 0, false},
    {SCHEMA_STANDALONE, "", "", "main.panack", "Second", 1, 0, 0, false}
  };
  VMSchemaType types[] = {
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}
  };
  uint32_t binders[] = {0, 0, 1}, argument = 0;
  VMSchemaInput input = {records, 2, types, 4, &argument, 1, NULL, 0, binders, 3};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
  size_t owner_charge = vm_schema_owner_charge(owner);
  VMSchemaHandle *first = NULL, *again = NULL, *array = NULL, *other = NULL;
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
  size_t handle_charge = vm_schema_budget_used(budget) - owner_charge;
  assert(handle_charge);
  assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == first);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
  vm_schema_handle_release(again);
  VMSchemaOwner *foreign = vm_schema_owner_create(budget, &input, &status); assert(foreign);
  assert(vm_schema_resolve(foreign, 0, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_OK && other != first);
  assert(vm_schema_resolve(owner, 0, 2, &other, 1, &again) == SCHEMA_INVALID && !again);
  assert(vm_schema_resolve(owner, 0, 3, NULL, 0, &again) == SCHEMA_INVALID && !again);
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, &first, 1, &again) == SCHEMA_INVALID && !again);
  assert(vm_schema_resolve(owner, 0, 2, &first, 1, &again) == SCHEMA_OK && again == first);
  vm_schema_handle_release(again); vm_schema_handle_release(other); vm_schema_owner_release(foreign);
  assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_OK);
  assert(vm_schema_handle_argument(array, 0) == first);
  vm_schema_handle_release(first);
  vm_schema_handle_release(array); /* Last nominal release happens through the child worklist. */
  assert(vm_schema_budget_used(budget) == owner_charge);
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
  Value *value = NULL;
  assert(vm_schema_record_create(first, NULL, 0, &value) == SCHEMA_OK);
  assert(vm_schema_budget_used(budget) == owner_charge + handle_charge + sizeof(ExtendedValue));
  vm_schema_owner_release(owner); /* The escaped value and handle keep the owner alive. */
  vm_schema_budget_close(budget);
  assert(vm_schema_resolve(vm_schema_handle_owner(first), 0, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_CLOSED && !again);
  assert(!strcmp(vm_schema_record(vm_schema_handle_owner(first), 0)->name, "First"));
  vm_schema_handle_release(first); release(value);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);

  for (size_t shortfall = 0; shortfall < 2; shortfall++) {
    budget = vm_schema_budget_create(owner_charge + handle_charge - shortfall); assert(budget);
    owner = vm_schema_owner_create(budget, &input, &status); assert(owner);
    status = vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &first);
    if (shortfall) {
      assert(status == SCHEMA_LIMIT && !first && vm_schema_budget_used(budget) == owner_charge);
    } else {
      assert(status == SCHEMA_OK && first);
      assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == first);
      assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &other) == SCHEMA_LIMIT && !other);
      assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_LIMIT && !array);
      assert(vm_schema_budget_used(budget) == owner_charge + handle_charge);
      vm_schema_handle_release(again); vm_schema_handle_release(first);
      assert(vm_schema_budget_used(budget) == owner_charge);
      // A failed parent resolution must remove its newly created child's weak slot.
      assert(vm_schema_resolve(owner, 3, VM_SCHEMA_CLOSED, NULL, 0, &array) == SCHEMA_LIMIT && !array);
      assert(vm_schema_budget_used(budget) == owner_charge);
      assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK);
      vm_schema_handle_release(again);
    }
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  }
}

static void uniform_nominal_arrays(void) {
  VMSchemaRecord records[] = {
    {SCHEMA_STANDALONE, "", "", "main.panack", "First", 0, 0, 0, false},
    {SCHEMA_STANDALONE, "", "", "main.panack", "Second", 1, 0, 0, false},
    {SCHEMA_STANDALONE, "", "", "main.panack", "Choice", 2, 0, 0, false}
  };
  VMSchemaType types[] = {
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1}
  };
  uint32_t binders[] = {0, 0, 0}, arguments[] = {0, 1, 2};
  VMSchemaInput input = {records, 3, types, 6, arguments, 3, NULL, 0, binders, 3};
  VMSchemaEnum group = {2, 0, 2};
  VMSchemaVariant choices[] = {{"Left", 0, 0}, {"Right", 0, 0}};
  VMSchemaVariants variants = {&group, 1, choices, 2, NULL, 0};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_full(budget, &input, NULL, &variants, &status); assert(owner);
  VMSchemaHandle *handles[6] = {0};
  for (size_t i = 0; i < 6; i++)
    assert(vm_schema_resolve(owner, (uint32_t)i, VM_SCHEMA_CLOSED, NULL, 0, &handles[i]) == SCHEMA_OK);
  Value *first = NULL, *second = NULL, *left = NULL, *right = NULL;
  assert(vm_schema_record_create(handles[0], NULL, 0, &first) == SCHEMA_OK);
  assert(vm_schema_record_create(handles[1], NULL, 0, &second) == SCHEMA_OK);
  assert(vm_schema_variant_create(handles[2], 0, NULL, 0, &left) == SCHEMA_OK);
  assert(vm_schema_variant_create(handles[2], 1, NULL, 0, &right) == SCHEMA_OK);
  bool matches = false;
  Value *choice_items[] = {left, right};
  Value *choice_array = value_sequence(V_ARRAY, choice_items, 2); assert(choice_array);
  assert(choice_array->as.sequence.uniform_nominal);
  assert(vm_schema_runtime_check(handles[5], choice_array, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(handles[3], choice_array, &matches) == SCHEMA_OK && !matches);
  Value *bad_items[] = {first, first, second};
  Value *bad = value_sequence(V_ARRAY, bad_items, 3); assert(bad && !bad->as.sequence.uniform_nominal);
  assert(vm_schema_runtime_check(handles[3], bad, &matches) == SCHEMA_OK && !matches);
  Value *raw = named_value(V_RECORD, "First", NULL, NULL, 0); assert(raw);
  for (size_t i = 0; i < 3; i++) {
    Value *items[] = {first, i == 0 ? raw : i == 1 ? left : NULL};
    Value *mixed = value_sequence(V_ARRAY, items, 2); assert(mixed && !mixed->as.sequence.uniform_nominal);
    assert(vm_schema_runtime_check(handles[3], mixed, &matches) == SCHEMA_OK && !matches);
    release(mixed);
  }
  Value *empty = value_sequence(V_ARRAY, NULL, 0); assert(empty && !empty->as.sequence.uniform_nominal);
  Value *prefix = value_array_append(empty, first), *extended = value_array_append(prefix, first);
  assert(prefix && extended && prefix->as.sequence.uniform_nominal && extended->as.sequence.uniform_nominal);
  assert(prefix->as.sequence.storage == extended->as.sequence.storage);
  Value *different = value_array_append(extended, second); assert(different && !different->as.sequence.uniform_nominal);
  assert(prefix->as.sequence.count == 1 && extended->as.sequence.count == 2);
  assert(vm_schema_runtime_check(handles[3], prefix, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(handles[3], extended, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(handles[3], different, &matches) == SCHEMA_OK && !matches);
  release(prefix); prefix = NULL; /* Leave the extension as the sole storage owner. */
  Value *shared_bad = value_array_append(extended, second); assert(shared_bad);
  assert(shared_bad->as.sequence.storage == extended->as.sequence.storage);
  assert(extended->as.sequence.uniform_nominal && !shared_bad->as.sequence.uniform_nominal);
  assert(vm_schema_runtime_check(handles[3], extended, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(handles[3], shared_bad, &matches) == SCHEMA_OK && !matches);
  release(shared_bad);
  Value *joins[] = {value_array_concat(empty, extended), value_array_concat(extended, empty),
    value_array_concat(extended, extended), value_array_concat(extended, bad)};
  for (size_t i = 0; i < 4; i++) {
    assert(joins[i] && joins[i]->as.sequence.uniform_nominal == (i < 3));
    assert(vm_schema_runtime_check(handles[3], joins[i], &matches) == SCHEMA_OK && matches == (i < 3));
    release(joins[i]);
  }
  size_t length = VM_SCHEMA_MAX_VALUE_WORK + 1;
  Value **many = calloc(length, sizeof(*many)); assert(many);
  for (size_t i = 0; i < length; i++) many[i] = first;
  Value *large = value_sequence(V_ARRAY, many, length); free(many);
  assert(large && large->as.sequence.uniform_nominal);
  size_t before = vm_schema_budget_used(budget);
  for (size_t i = 0; i < 100; i++)
    assert(vm_schema_runtime_check(handles[3], large, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_budget_used(budget) == before);
  size_t constant_work = 0;
  assert(vm_schema_runtime_check_work(handles[3], large, &matches, &constant_work) == SCHEMA_OK && matches);
  assert(constant_work == 5); /* Two schema visits, array, representative and stamp. */
  assert(vm_schema_structural_check(handles[3], large, &matches) == SCHEMA_INVALID && !matches);
  size_t work = VM_SCHEMA_MAX_VALUE_WORK - 1;
  assert(vm_schema_runtime_check_work(handles[3], large, &matches, &work) == SCHEMA_LIMIT && !matches);
  VMSchemaOwner *foreign = vm_schema_owner_create_full(budget, &input, NULL, &variants, &status); assert(foreign);
  VMSchemaHandle *foreign_first = NULL;
  assert(vm_schema_resolve(foreign, 0, VM_SCHEMA_CLOSED, NULL, 0, &foreign_first) == SCHEMA_OK);
  Value *foreign_value = NULL;
  assert(vm_schema_record_create(foreign_first, NULL, 0, &foreign_value) == SCHEMA_OK);
  Value *foreign_array = value_sequence(V_ARRAY, &foreign_value, 1); assert(foreign_array && foreign_array->as.sequence.uniform_nominal);
  assert(vm_schema_runtime_check(handles[3], foreign_array, &matches) == SCHEMA_OK && !matches);
  Value *foreign_join = value_array_concat(extended, foreign_array); assert(foreign_join && !foreign_join->as.sequence.uniform_nominal);
  assert(vm_schema_runtime_check(handles[3], foreign_join, &matches) == SCHEMA_OK && !matches);
  release(foreign_join); release(foreign_array); release(foreign_value);
  vm_schema_handle_release(foreign_first); vm_schema_owner_release(foreign);
  vm_schema_budget_close(budget);
  assert(vm_schema_runtime_check(handles[3], large, &matches) == SCHEMA_OK && matches);
  release(large); release(different); release(extended); release(prefix); release(empty);
  release(raw); release(bad); release(choice_array); release(right); release(left); release(second); release(first);
  for (size_t i = 0; i < 6; i++) vm_schema_handle_release(handles[i]);
  vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static VMSchemaOwner *shared_call_owner(VMSchemaBudget *budget, bool invalid_binder,
                                        VMSchemaStatus *status)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t argument = 0, binders[] = {0, 0, 1}, parameter = 1;
    VMSchemaInput input = {.types = types,
                           .type_count = 2,
                           .arguments = &argument,
                           .argument_count = 1,
                           .binders = binders,
                           .binder_count = 3};
    VMSchemaFunction contracts[] = {{7, 0, 0, 1, 1, SCHEMA_PURE},
                                    {257, 1, 0, 1, 1, SCHEMA_PURE},
                                    {4095, 2, 0, 1, 1, SCHEMA_PURE}};
    if (invalid_binder) {
        contracts[0].binder = 3;
    }
    VMSchemaFunctions functions = {contracts, 3, &parameter, 1};
    return vm_schema_owner_create_with_functions(budget, &input, &functions, status);
}

static void idle_call_environments(void)
{
    VMSchemaStatus status;
    size_t exact = 0;
    for (unsigned pass = 0; pass < 2; pass++) {
        VMSchemaBudget *budget = vm_schema_budget_create(pass ? exact : SIZE_MAX);
        assert(budget);
        VMSchemaOwner *owner = shared_call_owner(budget, false, &status);
        VMSchemaOwner *other = shared_call_owner(budget, false, &status);
        assert(owner && other && vm_schema_calls_begin(owner));
        assert(!vm_schema_calls_begin(owner) && !vm_schema_calls_begin(other));
        size_t base = vm_schema_budget_used(budget);
        VMSchemaCall *first = NULL, *next = NULL;
        assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
        if (!pass) exact = vm_schema_budget_used(budget);
        vm_schema_call_finish(first);
        assert(vm_schema_budget_used(budget) == exact && exact > base);
        call_rejected(owner, budget, 7, NULL, 1, SCHEMA_INVALID);
        assert(vm_schema_call_create(owner, 7, NULL, 0, &next) == SCHEMA_OK && first == next);
        assert(vm_schema_call_retain(next));
        vm_schema_call_finish(next);
        vm_schema_call_release(next);
        assert(vm_schema_budget_used(budget) == base);

        assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
        vm_schema_call_finish(first);
        /* Same numeric function ID in another owner. At the exact limit its
         * allocation must reclaim the idle call and its complete type graph. */
        assert(vm_schema_call_create(other, 7, NULL, 0, &next) == SCHEMA_OK);
        assert(vm_schema_call_function(next) == vm_schema_function(other, 0));
        vm_schema_call_finish(next);
        assert(vm_schema_budget_used(budget) == (pass ? base : exact));
        vm_schema_calls_end(owner);
        assert(vm_schema_budget_used(budget) == base);

        assert(vm_schema_calls_begin(other));
        assert(vm_schema_call_create(other, 257, NULL, 0, &next) == SCHEMA_OK);
        vm_schema_call_finish(next);
        vm_schema_budget_close(budget);
        assert(vm_schema_budget_used(budget) == base);
        call_rejected(other, budget, 257, NULL, 0, SCHEMA_CLOSED);
        vm_schema_calls_end(other);
        assert(!vm_schema_calls_begin(owner));
        vm_schema_owner_release(other);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
    }

    /* More contracts than slots. Only the latest occupant can remain idle. */
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    uint32_t binders[17] = {0};
    VMSchemaType nat = {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
    VMSchemaInput input = {.types = &nat, .type_count = 1, .binders = binders, .binder_count = 17};
    VMSchemaFunction contracts[17];
    for (uint32_t i = 0; i < 17; i++)
        contracts[i] = (VMSchemaFunction){i, i, 0, 0, 0, SCHEMA_PURE};
    VMSchemaFunctions functions = {contracts, 17, NULL, 0};
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &functions, &status);
    assert(owner && vm_schema_calls_begin(owner));
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(owner, 0, NULL, 0, &call) == SCHEMA_OK);
    size_t single = vm_schema_budget_used(budget);
    vm_schema_call_finish(call);
    assert(vm_schema_call_create(owner, 16, NULL, 0, &call) == SCHEMA_OK);
    assert(vm_schema_budget_used(budget) > single);
    vm_schema_call_finish(call);
    assert(vm_schema_budget_used(budget) == single);
    assert(vm_schema_call_create(owner, 0, NULL, 0, &call) == SCHEMA_OK);
    assert(vm_schema_call_function(call) == vm_schema_function(owner, 0));
    vm_schema_calls_end(owner);
    assert(vm_schema_budget_used(budget) == single);
    vm_schema_call_release(call);
    vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
}

static void shared_call_environments(void)
{
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
    assert(budget);
    VMSchemaStatus status;
    assert(!shared_call_owner(budget, true, &status) && status == SCHEMA_INVALID);
    assert(!vm_schema_budget_used(budget));
    VMSchemaOwner *owner = shared_call_owner(budget, false, &status);
    assert(owner && status == SCHEMA_OK);
    size_t owner_charge = vm_schema_owner_charge(owner);
    VMSchemaCall *first = NULL, *again = NULL, *other = NULL;
    assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
    size_t complete = vm_schema_budget_used(budget);
    assert(vm_schema_call_create(owner, 7, NULL, 0, &again) == SCHEMA_OK && first == again);
    assert(vm_schema_budget_used(budget) == complete);
    assert(vm_schema_call_create(owner, 257, NULL, 0, &other) == SCHEMA_OK && other != first);
    assert(vm_schema_call_function(other)->function == 257);
    vm_schema_call_release(other);
    assert(vm_schema_budget_used(budget) == complete);
    VMSchemaOwner *foreign = shared_call_owner(budget, false, &status);
    assert(foreign);
    assert(vm_schema_call_create(foreign, 7, NULL, 0, &other) == SCHEMA_OK && other != first);
    VMSchemaHandle *nat = NULL, *foreign_nat = NULL;
    assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &nat) == SCHEMA_OK);
    assert(vm_schema_resolve(foreign, 0, VM_SCHEMA_CLOSED, NULL, 0, &foreign_nat) == SCHEMA_OK);
    call_rejected(owner, budget, 7, &nat, 1, SCHEMA_INVALID);
    call_rejected(owner, budget, 7, NULL, 1, SCHEMA_INVALID);
    call_rejected(owner, budget, 0, NULL, 0, SCHEMA_INVALID);
    call_rejected(owner, budget, 4095, NULL, 0, SCHEMA_INVALID);
    call_rejected(owner, budget, 4095, &foreign_nat, 1, SCHEMA_INVALID);
    VMSchemaCall *generic = NULL, *generic_again = NULL;
    assert(vm_schema_call_create(owner, 4095, &nat, 1, &generic) == SCHEMA_OK);
    assert(vm_schema_call_create(owner, 4095, &nat, 1, &generic_again) == SCHEMA_OK);
    assert(generic != generic_again);
    vm_schema_call_release(generic);
    vm_schema_call_release(generic_again);
    vm_schema_handle_release(nat);
    vm_schema_handle_release(foreign_nat);
    vm_schema_owner_release(foreign);
    vm_schema_call_release(other);
    vm_schema_call_release(first);
    assert(vm_schema_budget_used(budget) == complete);
    vm_schema_call_release(again);
    assert(vm_schema_budget_used(budget) == owner_charge);
    assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
    vm_schema_owner_release(owner); /* The live call keeps its owner and contract alive. */
    assert(vm_schema_call_create(owner, 7, NULL, 0, &again) == SCHEMA_OK && again == first);
    vm_schema_budget_close(budget);
    call_rejected(owner, budget, 7, NULL, 0, SCHEMA_CLOSED);
    assert(vm_schema_call_function(first)->function == 7);
    vm_schema_call_release(first);
    vm_schema_call_release(again);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);

    /* Cover every partial charge, including parameter and result construction.
     * Failed construction must never publish a usable weak slot. */
    for (size_t limit = owner_charge - 1; limit <= complete; limit++) {
        budget = vm_schema_budget_create(limit);
        assert(budget);
        owner = shared_call_owner(budget, false, &status);
        if (limit < owner_charge) {
            assert(!owner && status == SCHEMA_LIMIT);
        } else {
            assert(owner && status == SCHEMA_OK);
            if (limit < complete) {
                call_rejected(owner, budget, 7, NULL, 0, SCHEMA_LIMIT);
                call_rejected(owner, budget, 7, NULL, 0, SCHEMA_LIMIT);
            } else {
                assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
                assert(vm_schema_budget_used(budget) == limit);
                assert(vm_schema_call_create(owner, 7, NULL, 0, &again) == SCHEMA_OK &&
                       again == first);
                assert(vm_schema_budget_used(budget) == limit);
                vm_schema_call_release(first);
                vm_schema_call_release(again);
                assert(vm_schema_budget_used(budget) == owner_charge);
                assert(vm_schema_call_create(owner, 7, NULL, 0, &first) == SCHEMA_OK);
                vm_schema_call_release(first);
            }
            assert(vm_schema_budget_used(budget) == owner_charge);
            vm_schema_owner_release(owner);
        }
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
    }
}

static VMSchemaOwner *result_reuse_owner(VMSchemaBudget *budget)
{
  VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "results.panack", "Seven", 0, 0, 0, false};
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_PARAMETER, 0, 2, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0}
  };
  uint32_t arguments[] = {0, 3}, binders[] = {0, 0, 1, 0}, parameter = 1;
  VMSchemaInput input = {&record, 1, types, 6, arguments, 2, NULL, 0, binders, 4};
  VMSchemaFunction contracts[] = {{7, 1, 0, 1, 1, SCHEMA_PURE},
    {11, 2, 1, 0, 4, SCHEMA_PURE}, {19, 3, 1, 0, 5, SCHEMA_PURE}};
  VMSchemaFunctions functions = {contracts, 3, &parameter, 1};
  VMSchemaGuard guard = {0, 0, 0, 3};
  VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""},
    {GUARD_NAT_LITERAL, 0, 0, "7"}, {GUARD_TERM_EQ, 0, 1, ""}};
  VMSchemaGuards guards = {&guard, 1, nodes, 3};
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_guarded(budget, &input, &functions, NULL,
                                                       &guards, &status);
  assert(owner && status == SCHEMA_OK);
  return owner;
}

static void retained_call_results(void)
{
  size_t exact = 0;
  for (size_t pass = 0; pass < 2; pass++) {
    VMSchemaBudget *budget = vm_schema_budget_create(pass ? exact : SIZE_MAX);
    assert(budget);
    VMSchemaOwner *owner = result_reuse_owner(budget);
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(owner, 7, NULL, 0, &call) == SCHEMA_OK);
    size_t used = vm_schema_budget_used(budget);
    if (!pass) exact = used;
    else assert(used == exact);
    VMSchemaHandle *first = NULL, *second = NULL;
    assert(vm_schema_call_resolve(call, 1, &first) == SCHEMA_OK);
    assert(first == vm_schema_call_result(call));
    assert(vm_schema_call_resolve(call, 1, &second) == SCHEMA_OK && second == first);
    assert(vm_schema_budget_used(budget) == used);
    vm_schema_handle_release(second);
    /* Equal structure is not sufficient: only the exact result expression hits. */
    VMSchemaStatus status = vm_schema_call_resolve(call, 2, &second);
    if (pass) assert(status == SCHEMA_LIMIT && !second);
    else {
      bool matches = false;
      assert(status == SCHEMA_OK && second != first);
      assert(vm_schema_handle_equal(first, second, &matches) == SCHEMA_OK && matches);
      vm_schema_handle_release(second);
    }
    assert(vm_schema_budget_used(budget) == used);
    second = first;
    assert(vm_schema_call_resolve(call, UINT32_MAX, &second) == SCHEMA_INVALID && !second);
    assert(vm_schema_call_resolve(call, 1, NULL) == SCHEMA_INVALID);
    vm_schema_budget_close(budget);
    second = first;
    assert(vm_schema_call_resolve(call, 1, &second) == SCHEMA_CLOSED && !second);
    assert(vm_schema_call_resolve(call, UINT32_MAX, &second) == SCHEMA_INVALID && !second);
    vm_schema_call_release(call);
    vm_schema_owner_release(owner);
    /* The independently retained result remains valid after call/owner teardown. */
    assert(vm_schema_handle_kind(first) == SCHEMA_COLLECTION);
    assert(vm_schema_handle_target(vm_schema_handle_argument(first, 0)) == SCHEMA_NAT);
    assert(vm_schema_budget_used(budget) > 0);
    vm_schema_handle_release(first);
    assert(!vm_schema_budget_used(budget));
    vm_schema_budget_release(budget);
  }
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaOwner *owner = result_reuse_owner(budget);
  VMSchemaHandle *natural = NULL, *result = NULL;
  assert(vm_schema_resolve(owner, 0, VM_SCHEMA_CLOSED, NULL, 0, &natural) == SCHEMA_OK);
  VMSchemaCall *generic = NULL, *guarded = NULL;
  assert(vm_schema_call_create(owner, 11, &natural, 1, &generic) == SCHEMA_OK);
  vm_schema_handle_release(natural);
  assert(vm_schema_call_resolve(generic, 4, &result) == SCHEMA_OK);
  assert(result == vm_schema_call_result(generic));
  Value *seven = value_size(7), *text = value_data(V_STR, (const uint8_t *)"bad", 3);
  assert(seven && text);
  Value *good = value_sequence(V_ARRAY, &seven, 1), *bad = value_sequence(V_ARRAY, &text, 1);
  assert(good && bad);
  bool matches = false;
  assert(vm_schema_runtime_check(result, good, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(result, bad, &matches) == SCHEMA_OK && !matches);
  vm_schema_handle_release(result);
  assert(vm_schema_call_create(owner, 19, NULL, 0, &guarded) == SCHEMA_OK);
  size_t used = vm_schema_budget_used(budget);
  assert(vm_schema_call_resolve(guarded, 5, &result) == SCHEMA_OK);
  assert(result == vm_schema_call_result(guarded) && vm_schema_budget_used(budget) == used);
  Value *eight = value_size(8); assert(eight);
  assert(vm_schema_runtime_check(result, seven, &matches) == SCHEMA_OK && matches);
  assert(vm_schema_runtime_check(result, eight, &matches) == SCHEMA_OK && !matches);
  release(eight); release(bad); release(good); release(text); release(seven);
  vm_schema_handle_release(result); vm_schema_call_release(guarded);
  vm_schema_call_release(generic); vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static VMSchemaOwner *root_sharing_owner(VMSchemaBudget *budget)
{
  VMSchemaRecord records[] = {{SCHEMA_STANDALONE, "", "", "roots", "Box", 0, 0, 1, false},
    {SCHEMA_STANDALONE, "", "", "roots", "Nonempty", 1, 0, 0, false}};
  VMSchemaType types[] = {
    {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_PARAMETER, 0, 0, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1},
    {SCHEMA_GUARD, 1, VM_SCHEMA_CLOSED, 0, 0},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 1},
    {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1},
    {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 3, 1}
  };
  uint32_t arguments[] = {0, 1, 2, 5}, binders[] = {1, 0};
  VMSchemaField field = {"value", 1};
  VMSchemaInput input = {records, 2, types, 10, arguments, 4, &field, 1, binders, 2};
  /* A forward guard base is validated closed before deriving root eligibility. */
  VMSchemaGuard guard = {1, 6, 0, 1};
  VMSchemaGuardNode node = {GUARD_LEN_GE, 0, 0, "1"};
  VMSchemaGuards guards = {&guard, 1, &node, 1};
  VMSchemaStatus status;
  VMSchemaOwner *owner = vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status);
  assert(owner && status == SCHEMA_OK);
  return owner;
}

static void closed_root_sharing(void)
{
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaOwner *owner = root_sharing_owner(budget);
  size_t baseline = vm_schema_budget_used(budget);
  VMSchemaHandle *first = NULL, *again = NULL, *parent = NULL, *left = NULL, *right = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
  size_t used = vm_schema_budget_used(budget);
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == first);
  assert(vm_schema_budget_used(budget) == used);
  assert(vm_schema_resolve(owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_OK);
  assert(vm_schema_handle_argument(parent, 0) != first); /* No child lookup/publication. */
  vm_schema_handle_release(parent);
  assert(vm_schema_resolve(owner, 6, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_OK && parent != first);
  bool equal = false;
  assert(vm_schema_handle_equal(parent, first, &equal) == SCHEMA_OK && equal);
  vm_schema_handle_release(parent);
  /* A closed expression may share under a valid generic environment. */
  assert(vm_schema_resolve(owner, 2, 0, &first, 1, &parent) == SCHEMA_OK && parent == first);
  vm_schema_handle_release(parent);
  assert(vm_schema_resolve(owner, 2, 0, NULL, 1, &parent) == SCHEMA_INVALID && !parent);
  assert(vm_schema_resolve(owner, 2, 0, NULL, 0, &parent) == SCHEMA_INVALID && !parent);
  assert(vm_schema_resolve(owner, 2, 99, &first, 1, &parent) == SCHEMA_INVALID && !parent);
  VMSchemaOwner *foreign = root_sharing_owner(budget);
  assert(vm_schema_resolve(foreign, 2, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_OK && parent != first);
  assert(vm_schema_resolve(owner, 2, 0, &parent, 1, &left) == SCHEMA_INVALID && !left);
  vm_schema_handle_release(parent); vm_schema_owner_release(foreign);
  assert(vm_schema_resolve(owner, 3, 0, &first, 1, &left) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 3, 0, &first, 1, &right) == SCHEMA_OK && right != left);
  assert(vm_schema_handle_argument(left, 0) == first && vm_schema_handle_argument(right, 0) == first);
  vm_schema_handle_release(first); vm_schema_handle_release(again);
  vm_schema_handle_release(left); vm_schema_handle_release(right); /* Last root ref is a child. */
  assert(vm_schema_budget_used(budget) == baseline);
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &left) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &right) == SCHEMA_OK && right == left);
  vm_schema_handle_release(left); vm_schema_handle_release(right);
  assert(vm_schema_resolve(owner, 8, 0, &first, 1, &left) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 8, 0, &first, 1, &right) == SCHEMA_OK && right != left);
  vm_schema_handle_release(left); vm_schema_handle_release(right); vm_schema_handle_release(first);
  assert(vm_schema_resolve(owner, 5, VM_SCHEMA_CLOSED, NULL, 0, &first) == SCHEMA_OK);
  assert(vm_schema_resolve(owner, 5, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == first);
  assert(vm_schema_resolve(owner, 9, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_OK);
  assert(vm_schema_handle_argument(parent, 0) != first);
  vm_schema_handle_release(parent);
  Value *empty = value_sequence(V_ARRAY, NULL, 0), *number = value_size(1);
  Value *array = value_sequence(V_ARRAY, &number, 1); assert(empty && number && array);
  assert(vm_schema_runtime_check(first, empty, &equal) == SCHEMA_OK && !equal);
  assert(vm_schema_runtime_check(first, array, &equal) == SCHEMA_OK && equal);
  release(array); release(number); release(empty);
  vm_schema_budget_close(budget);
  assert(vm_schema_resolve(owner, 5, VM_SCHEMA_CLOSED, NULL, 0, &parent) == SCHEMA_CLOSED && !parent);
  vm_schema_owner_release(owner);
  assert(vm_schema_handle_kind(first) == SCHEMA_GUARD);
  vm_schema_handle_release(first); vm_schema_handle_release(again);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void root_slot_charge(void)
{
  VMSchemaType types[65];
  types[0] = (VMSchemaType){SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
  for (size_t i = 1; i < 65; i++)
    types[i] = (VMSchemaType){SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1};
  uint32_t argument = 0;
  VMSchemaInput input = {.types = types, .type_count = 1, .arguments = &argument, .argument_count = 1};
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
  VMSchemaStatus status;
  VMSchemaOwner *small = vm_schema_owner_create(budget, &input, &status); assert(small);
  input.type_count = 65;
  VMSchemaOwner *large = vm_schema_owner_create(budget, &input, &status); assert(large);
  assert(vm_schema_owner_charge(large) - vm_schema_owner_charge(small) ==
         64 * (sizeof(VMSchemaType) + sizeof(VMSchemaHandle *)) + sizeof(uint64_t));
  VMSchemaHandle *a = NULL, *b = NULL, *again = NULL;
  assert(vm_schema_resolve(large, 63, VM_SCHEMA_CLOSED, NULL, 0, &a) == SCHEMA_OK);
  assert(vm_schema_resolve(large, 64, VM_SCHEMA_CLOSED, NULL, 0, &b) == SCHEMA_OK && a != b);
  assert(vm_schema_resolve(large, 63, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == a);
  vm_schema_handle_release(again);
  assert(vm_schema_resolve(large, 64, VM_SCHEMA_CLOSED, NULL, 0, &again) == SCHEMA_OK && again == b);
  vm_schema_handle_release(again); vm_schema_handle_release(a); vm_schema_handle_release(b);
  size_t charge = vm_schema_owner_charge(large);
  vm_schema_owner_release(small); vm_schema_owner_release(large);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
  budget = vm_schema_budget_create(charge - 1); assert(budget);
  assert(!vm_schema_owner_create(budget, &input, &status) && status == SCHEMA_LIMIT);
  assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void empty_array_contract_case(uint32_t member,unsigned cache,size_t limit,bool measure,size_t *base_out,size_t *delta_out)
{
 uint32_t binders[]={0,0,0},args[]={0,1,2,3},payloads[]={member};
 VMSchemaRecord records[]={{SCHEMA_STANDALONE,"","","empty","Leaf",0,0,0, false},
 {SCHEMA_STANDALONE,"","","empty","Container",1,0,1, false},
 {SCHEMA_STANDALONE,"","","empty","Choice",2,0,0, false}};
 VMSchemaType types[]={{SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
 {SCHEMA_CORE,SCHEMA_VOID,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,0},
 {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,0,1},
 {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,1,1},
 {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,2,1},
 {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,3,1},
 {SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,0,0}};
 VMSchemaField fields[]={{"items",member}};
 VMSchemaEnum group={2,0,1};VMSchemaVariant variant={"Items",0,1};
 VMSchemaVariants variants={&group,1,&variant,1,payloads,1};
 VMSchemaInput input={records,3,types,9,args,4,fields,1,binders,3};
 VMSchemaBudget *budget=vm_schema_budget_create(limit);assert(budget);
 VMSchemaStatus status;VMSchemaOwner *owner=vm_schema_owner_create_full(budget,&input,NULL,&variants,&status);assert(owner);
 VMSchemaHandle *parent=NULL,*choice=NULL,*held=NULL;
 assert(vm_schema_resolve(owner,7,VM_SCHEMA_CLOSED,NULL,0,&parent)==SCHEMA_OK);
 assert(vm_schema_resolve(owner,8,VM_SCHEMA_CLOSED,NULL,0,&choice)==SCHEMA_OK);
 if(cache)assert(vm_schema_resolve(owner,cache==2?member:args[member-3],VM_SCHEMA_CLOSED,NULL,0,&held)==SCHEMA_OK);
 size_t base=vm_schema_budget_used(budget);
 if(measure){VMSchemaHandle *root=NULL;assert(vm_schema_resolve(owner,member,VM_SCHEMA_CLOSED,NULL,0,&root)==SCHEMA_OK);*base_out=base;*delta_out=vm_schema_budget_used(budget)-base;vm_schema_handle_release(root);}
 else {
  Value *empty=value_sequence(V_ARRAY,NULL,0),*nat=value_size(1);assert(empty&&nat);
  Value *full=value_sequence(V_ARRAY,&nat,1);assert(full);
  const size_t seeds[]={0,VM_SCHEMA_MAX_VALUE_WORK-5,VM_SCHEMA_MAX_VALUE_WORK-3,VM_SCHEMA_MAX_VALUE_WORK-2,VM_SCHEMA_MAX_VALUE_WORK-1,VM_SCHEMA_MAX_VALUE_WORK,VM_SCHEMA_MAX_VALUE_WORK+1,SIZE_MAX-1,SIZE_MAX};
  for(unsigned kind=0;kind<2;kind++)for(unsigned value=0;value<4;value++)for(size_t i=0;i<sizeof(seeds)/sizeof(*seeds);i++){
   Value *item=value==0?empty:value==1?full:value==2?value_bool(false):NULL;
   Value probe={.kind=kind?V_VARIANT:V_RECORD,.as.named={.count=1,.values=&item}};
   /* The public resolve/check path remains the oracle for the specialised
    * constructor path, including all work-counter and budget failures. */
   VMSchemaHandle *resolved=NULL;
   VMSchemaStatus expected=kind?vm_schema_variant_payload(choice,0,0,&resolved):
                                vm_schema_record_field(parent,0,&resolved);
   bool expected_match=false;size_t expected_work=seeds[i];
   if(expected==SCHEMA_OK)
    expected=vm_schema_runtime_check_work(resolved,item,&expected_match,&expected_work);
   vm_schema_handle_release(resolved);assert(vm_schema_budget_used(budget)==base);
   size_t work=seeds[i];bool matches=true;
   status=vm_schema_nominal_members_check_work(kind?choice:parent,&probe,0,&matches,&work);
   assert(status==expected&&matches==expected_match&&work==expected_work);
   assert(vm_schema_budget_used(budget)==base);

  }
  vm_schema_budget_close(budget);Value *items[]={empty};bool matches=true;
  assert(vm_schema_record_fields_check(parent,items,1,&matches)==SCHEMA_CLOSED&&!matches);
  assert(vm_schema_variant_payloads_check(choice,0,items,1,&matches)==SCHEMA_CLOSED&&!matches);
  release(full);release(empty);release(nat);
 }
 vm_schema_handle_release(held);vm_schema_handle_release(parent);vm_schema_handle_release(choice);vm_schema_owner_release(owner);assert(!vm_schema_budget_used(budget));vm_schema_budget_release(budget);
}
static void empty_array_member_contracts(void)
{
    for(uint32_t member=3;member<=6;member++) {
        for(unsigned cache=0;cache<3;cache++) {
            size_t base=0,delta=0;
            empty_array_contract_case(member,cache,SIZE_MAX,true,&base,&delta);
            empty_array_contract_case(member,cache,SIZE_MAX,false,NULL,NULL);
            empty_array_contract_case(member,cache,base+delta,false,NULL,NULL);
            if(delta) empty_array_contract_case(member,cache,base+delta-1,false,NULL,NULL);
        }
    }
}

static void native_result_names(void)
{
    static const char *const names[] = {
        "path_to_text", "path_append", "path_filename",
        "duration_from_seconds", "path_from_text", "path_from_native"
    };
    _Static_assert(sizeof(names) / sizeof(names[0]) == TYPED_NATIVE_RESULT_COUNT,
                   "cover every native result classifier");
    assert(typed_native_result_id(NULL) == -1 && typed_native_result_id("") == -1);
    for (int i = 0; i < TYPED_NATIVE_RESULT_COUNT; i++) {
        const char *name = names[i];
        assert(typed_native_result_id(name) == i);
        char changed[64];
        size_t length = strlen(name);
        assert(length + 2 <= sizeof(changed));
        memcpy(changed, name, length + 1);
        for (size_t j = 0; j < length; j++) {
            changed[j] = 'X';
            assert(typed_native_result_id(changed) == -1);
            changed[j] = '\0';
            assert(typed_native_result_id(changed) == -1);
            changed[j] = name[j];
        }
        changed[length] = '_';
        changed[length + 1] = '\0';
        assert(typed_native_result_id(changed) == -1);
    }
}

static void opaque_snapshot_eligibility(void) {
  for (unsigned callable = 0; callable < 2; callable++) {
    for (unsigned stored = 0; stored < 3; stored++) {
      VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "m", "Hidden", 0, 0, 1, true};
      VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {callable ? SCHEMA_CALLABLE : SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 1, 1},
        {SCHEMA_PARAMETER, 0, 0, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1}
      };
      uint32_t arguments[] = {0, 1, 3}, binder = 1;
      VMSchemaField field = {"private", stored == 0 ? 0 : stored == 1 ? 3 : 4};
      VMSchemaInput input = {&record, 1, types, 5, arguments, 3, &field, 1, &binder, 1};
      VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
      VMSchemaStatus status;
      VMSchemaOwner *owner = vm_schema_owner_create(budget, &input, &status);
      VMSchemaHandle *type = NULL;
      assert(owner && status == SCHEMA_OK);
      assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
      assert(vm_schema_snapshot_eligible(type) == (stored == 0));
      vm_schema_handle_release(type); vm_schema_owner_release(owner);
      assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    }
  }
}

static void opaque_record_contracts(void) {
  const uint8_t extension[] = {'O','P','Q','1', 0,0,0,1, 0,0,0,0};
  uint8_t bytes[sizeof(schema_bytes) + 2 * sizeof(extension)];
  memcpy(bytes, schema_bytes, sizeof(schema_bytes));
  memcpy(bytes + sizeof(schema_bytes), extension, sizeof(extension));
  size_t length = sizeof(schema_bytes) + sizeof(extension);
  VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX);
  VMSchemaOwner *owner = NULL;
  assert(budget && decode_schema(bytes, length, budget, &owner) == SCHEMA_OK);
  assert(vm_schema_record(owner, 0)->opaque);
  VMSchemaHandle *type = NULL;
  assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
  Value *text = value_data(V_STR, (const uint8_t *)"hidden", 6), *value = NULL;
  assert(text && vm_schema_record_create(type, &text, 1, &value) == SCHEMA_OK);
  release(text);
  Value *raw = named_value(V_RECORD, value->as.named.name, value->as.named.names, value->as.named.values, 1);
  bool matches = true;
  assert(raw && vm_schema_runtime_check(type, raw, &matches) == SCHEMA_OK && !matches);
  release(raw);
  VMSnapshotBudget *snapshots = vm_snapshot_budget_create(SIZE_MAX, 256, 65536);
  Value *copy = NULL;
  assert(snapshots && vm_snapshot_create(snapshots, type, value, &copy) == SNAPSHOT_OK);
  assert(value_equal(value, copy) == VALUE_EQUAL);
  vm_schema_handle_release(type);
  vm_schema_owner_release(owner);
  for (int display = 0; display < 2; display++) {
    Buffer output = {0};
    assert(render(&output, copy, display != 0));
    assert(output.length == 13 && !memcmp(output.data, "Box(<opaque>)", 13));
    free(output.data);
    Value *array = value_sequence(V_ARRAY, &copy, 1);
    output = (Buffer){0};
    assert(array && render(&output, array, display != 0));
    assert(output.length == 15 && !memcmp(output.data, "[Box(<opaque>)]", 15));
    free(output.data); release(array);
  }
  release(copy); release(value); vm_snapshot_budget_release(snapshots);
  assert(!vm_schema_budget_used(budget));
  for (size_t n = sizeof(schema_bytes) + 1; n < length; n++)
    wire_rejected(budget, bytes, n, SCHEMA_INVALID);
  bytes[sizeof(schema_bytes) + 7] = 0;
  wire_rejected(budget, bytes, length, SCHEMA_INVALID);
  bytes[sizeof(schema_bytes) + 7] = 1;
  bytes[length - 1] = 1;
  wire_rejected(budget, bytes, length, SCHEMA_INVALID);
  bytes[length - 1] = 0;
  memcpy(bytes + length, extension, sizeof(extension));
  wire_rejected(budget, bytes, sizeof(bytes), SCHEMA_INVALID);
  memcpy(bytes + length, "GRD1\0\0\0\0\0\0\0\0", 12);
  wire_rejected(budget, bytes, sizeof(bytes), SCHEMA_INVALID);
  memcpy(bytes + sizeof(schema_bytes), "GRD1\0\0\0\0\0\0\0\0", 12);
  memcpy(bytes + length, extension, sizeof(extension));
  assert(decode_schema(bytes, sizeof(bytes), budget, &owner) == SCHEMA_OK);
  assert(vm_schema_record(owner, 0)->opaque);
  vm_schema_owner_release(owner);
  assert(!vm_schema_budget_used(budget));
  /* Two independent declarations exercise ordering, rather than rejecting a
   * duplicate merely because the count exceeds the declaration table. */
  uint8_t pair[sizeof(schema_bytes) + 28 + 4 + 16];
  memcpy(pair, schema_bytes, 48);
  pair[3] = 2; pair[19] = 2;
  memcpy(pair + 48, schema_bytes + 20, 28);
  memcpy(pair + 61, "Two", 3);
  pair[67] = 1; pair[75] = 0;
  memcpy(pair + 76, schema_bytes + 48, sizeof(schema_bytes) - 48);
  size_t end = sizeof(schema_bytes) + 28;
  memset(pair + end, 0, 4); end += 4;
  const uint8_t both[] = {'O','P','Q','1',0,0,0,2,0,0,0,0,0,0,0,1};
  memcpy(pair + end, both, sizeof(both));
  assert(decode_schema(pair, sizeof(pair), budget, &owner) == SCHEMA_OK);
  assert(vm_schema_record(owner, 0)->opaque && vm_schema_record(owner, 1)->opaque);
  vm_schema_owner_release(owner);
  pair[sizeof(pair) - 1] = 0;
  wire_rejected(budget, pair, sizeof(pair), SCHEMA_INVALID);
  pair[end + 11] = 1;
  wire_rejected(budget, pair, sizeof(pair), SCHEMA_INVALID);
  pair[end + 4] = 1;
  wire_rejected(budget, pair, sizeof(pair), SCHEMA_LIMIT);

  VMSchemaRecord guard_record = {SCHEMA_STANDALONE, "", "", "m", "Positive", 0, 0, 0, true};
  VMSchemaType natural = {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0};
  uint32_t binder = 0;
  VMSchemaInput input = {&guard_record, 1, &natural, 1, NULL, 0, NULL, 0, &binder, 1};
  VMSchemaGuard guard = {0, 0, 0, 1};
  VMSchemaGuardNode predicate = {GUARD_GT, 0, 0, "0"};
  VMSchemaGuards guards = {&guard, 1, &predicate, 1};
  VMSchemaStatus status;
  assert(!vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status));
  assert(status == SCHEMA_INVALID && !vm_schema_budget_used(budget));
  vm_schema_budget_release(budget);
}

void schema_contracts(void) {
  opaque_snapshot_eligibility();
  opaque_record_contracts();
  native_result_names();
  empty_array_member_contracts();
  closed_root_sharing();
  root_slot_charge();
  retained_call_results();
  shared_call_environments();
  idle_call_environments();
  shared_core_handles();
  resolution_workspace_reuse();
  uniform_nominal_arrays();
  shared_nominal_handles();
  binder_capacity();
  workspace_owner_sizes();
  typed_collection_values();
  conversion_limits();
  conversion_stored_depth();
  nominal_member_aggregate_work();
  call_variant_matches();
  nominal_group_lifetime();
  nominal_member_values();
  structural_depth_contracts();
  structural_value_contracts();
  scalar_and_identity_work_boundaries();
  shallow_resolution_contracts();
  scalar_value_contracts();
  record_member_schemas();
  collection_schemas();
  endpoint_profile_async_boundary();
  endpoint_descriptors();
  collection_schema_bytes_and_depth();
  schema_captured_frame_admission();
  schema_function_lookup();
  schema_direct_call_indices();
  schema_direct_call_native_target();
  schema_frame_admission();
  maximum_call_environment();
  distinct_call_arguments_and_charge();
  call_environments();
  call_environment_rollback();
  multiple_function_sections();
  function_section_decoding();
  function_metadata();
  schema_name_decoding();
  schema_artifact_boundary();
  schema_section_boundaries();
  schema_decoding();
  phantom_identity_and_comparison_work();
  closed_handles();
  instantiation_depth_and_budget();
  lifetime_and_budget();
  invalid_tables();
  depth_and_names();
  assert(!vm_schema_owner_retain(NULL));
  vm_schema_owner_release(NULL);
  vm_schema_budget_close(NULL);
  vm_schema_budget_release(NULL);
  assert(!vm_schema_budget_used(NULL) && !vm_schema_owner_charge(NULL));
}
