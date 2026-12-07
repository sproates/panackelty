/* Bounded experiment, not a production payload API. Observe actual Value death
 * without changing Value's layout or replacing the VM's reference counting. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "value.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { NODES = 128, PAIRS = 256, EDGES = 512, FIELDS = 32 };
typedef struct {
  size_t refs, used, limit;
  bool closed;
} Ledger;
typedef struct {
  size_t refs, charge;
  Ledger *ledger;
} Reservation;
static struct {
  void *node;
  Reservation *owner;
} retained[NODES];
static size_t fail_at, attempts, allocated_bytes;

static void ledger_drop(Ledger *ledger) {
  if (!--ledger->refs) {
    assert(!ledger->used);
    free(ledger);
  }
}

static void reservation_drop(Reservation *owner) {
  if (--owner->refs)
    return;
  assert(owner->ledger->used >= owner->charge);
  owner->ledger->used -= owner->charge;
  ledger_drop(owner->ledger);
  free(owner);
}

static void observed_free(void *pointer) {
  if (pointer)
    for (size_t i = 0; i < NODES; i++) {
      if (retained[i].node == pointer) {
        Reservation *owner = retained[i].owner;
        retained[i].node = NULL;
        reservation_drop(owner);
        break;
      }
    }
  free(pointer);
}

static void *observed_malloc(size_t size) {
  if (++attempts == fail_at)
    return NULL;
  void *result = malloc(size);
  if (result) {
    assert(size <= SIZE_MAX - allocated_bytes);
    allocated_bytes += size;
  }
  return result;
}

static void *observed_calloc(size_t count, size_t size) {
  if (++attempts == fail_at)
    return NULL;
  assert(!size || count <= SIZE_MAX / size);
  void *result = calloc(count, size);
  if (result) {
    assert(count * size <= SIZE_MAX - allocated_bytes);
    allocated_bytes += count * size;
  }
  return result;
}

#define free observed_free
#define malloc observed_malloc
#define calloc observed_calloc
#include "../../../src/vm/value.c"
#undef calloc
#undef malloc
#undef free

/* Handwritten schemas isolate the native representation question. Compiler
 * export is exercised separately; these are NOT authenticated artifact schemas.
 */
typedef struct Schema Schema;
struct Schema {
  ValueKind kind;
  bool nonempty;
  const char *name;
  size_t count;
  char **names;
  const Schema **children;
};
typedef enum { ACCEPTED, MISMATCH, LIMIT, NO_MEMORY, CLOSED, CYCLE } Status;
typedef struct {
  Value *value;
  const Schema *schema;
} Pair;
typedef struct {
  Value *source, *copy;
  bool ordered;
} Node;

static size_t children(Value *value) {
  return value->kind == V_ARRAY    ? value->as.sequence.count
         : value->kind == V_RECORD ? value->as.named.count
                                   : 0;
}

static Value *child(Value *value, size_t index) {
  return value->kind == V_ARRAY ? value->as.sequence.items[index]
                                : value->as.named.values[index];
}

static size_t node_index(Node *nodes, size_t count, Value *value) {
  for (size_t i = 0; i < count; i++)
    if (nodes[i].source == value)
      return i;
  return SIZE_MAX;
}

static bool charge_add(size_t *charge, size_t amount, size_t limit) {
  if (amount > limit - *charge)
    return false;
  *charge += amount;
  return true;
}

static Status snapshot_impl(Ledger *ledger, Value *input, const Schema *schema,
                            Value **out, size_t *validated_pairs,
                            size_t *copied_nodes) {
  *out = NULL;
  *validated_pairs = *copied_nodes = 0;
  if (ledger->closed)
    return CLOSED;
  Pair pairs[PAIRS] = {{input, schema}};
  Node nodes[NODES] = {0};
  size_t pair_count = 1, count = 0, edges = 0, charge = sizeof(Reservation);
  if (charge > ledger->limit - ledger->used)
    return LIMIT;
  size_t available = ledger->limit - ledger->used;
  for (size_t cursor = 0; cursor < pair_count; cursor++) {
    Value *value = pairs[cursor].value;
    const Schema *expected = pairs[cursor].schema;
    if (!value || !expected || value->kind != expected->kind)
      return MISMATCH;
    if (value->kind != V_STR && value->kind != V_ARRAY &&
        value->kind != V_RECORD)
      return MISMATCH;
    if (value->kind == V_STR && expected->nonempty && !value->as.bytes.length)
      return MISMATCH;
    if (value->kind == V_RECORD &&
        (!expected->name || strcmp(value->as.named.name, expected->name) ||
         value->as.named.count != expected->count))
      return MISMATCH;
    size_t length = children(value);
    if (length > FIELDS || length > EDGES - edges)
      return LIMIT;
    edges += length;
    bool fresh = node_index(nodes, count, value) == SIZE_MAX;
    if (fresh) {
      if (count == NODES || !charge_add(&charge, sizeof(Value), available))
        return LIMIT;
      nodes[count++].source = value;
      if (value->kind == V_STR) {
        if (value->as.bytes.length == SIZE_MAX ||
            !charge_add(&charge, value->as.bytes.length + 1, available))
          return LIMIT;
      } else {
        if (!charge_add(&charge, length * sizeof(Value *), available))
          return LIMIT;
        if (value->kind == V_RECORD &&
            (!charge_add(&charge, strlen(value->as.named.name) + 1,
                         available) ||
             !charge_add(&charge, length * sizeof(char *), available)))
          return LIMIT;
      }
    }
    for (size_t i = 0; i < length; i++) {
      if (!expected->children ||
          (value->kind == V_ARRAY && expected->count != 1))
        return MISMATCH;
      if (value->kind == V_RECORD) {
        if (!expected->names ||
            strcmp(value->as.named.names[i], expected->names[i]))
          return MISMATCH;
        if (fresh && !charge_add(&charge, strlen(value->as.named.names[i]) + 1,
                                 available))
          return LIMIT;
      }
      Pair next = {child(value, i),
                   expected->children[value->kind == V_ARRAY ? 0 : i]};
      bool seen = false;
      for (size_t j = 0; j < pair_count; j++)
        seen |= pairs[j].value == next.value && pairs[j].schema == next.schema;
      if (!seen) {
        if (pair_count == PAIRS)
          return LIMIT;
        pairs[pair_count++] = next;
      }
    }
  }
  /* Topological order rejects physical cycles before reserving or copying. */
  size_t order[NODES], ordered = 0;
  while (ordered < count) {
    size_t before = ordered;
    for (size_t i = 0; i < count; i++) {
      if (nodes[i].ordered)
        continue;
      bool ready = true;
      for (size_t j = 0; j < children(nodes[i].source); j++) {
        size_t at = node_index(nodes, count, child(nodes[i].source, j));
        assert(at != SIZE_MAX);
        ready &= nodes[at].ordered;
      }
      if (ready) {
        nodes[i].ordered = true;
        order[ordered++] = i;
      }
    }
    if (before == ordered)
      return CYCLE;
  }
  Reservation *owner = observed_malloc(sizeof(*owner));
  if (!owner)
    return NO_MEMORY;
  *owner = (Reservation){1, charge, ledger};
  ledger->refs++;
  ledger->used += charge;
  Status status = ACCEPTED;
  for (size_t step = 0; step < count; step++) {
    size_t at = order[step];
    Value *source = nodes[at].source, *copy;
    Value *items[FIELDS];
    for (size_t j = 0; j < children(source); j++)
      items[j] = nodes[node_index(nodes, count, child(source, j))].copy;
    if (source->kind == V_STR)
      copy = value_data(V_STR, source->as.bytes.data, source->as.bytes.length);
    else if (source->kind == V_ARRAY)
      copy = value_sequence(V_ARRAY, items, children(source));
    else
      copy = named_value(V_RECORD, source->as.named.name,
                         source->as.named.names, items, children(source));
    if (!copy) {
      status = NO_MEMORY;
      break;
    }
    size_t slot = 0;
    while (slot < NODES && retained[slot].node)
      slot++;
    if (slot == NODES) {
      release(copy);
      status = LIMIT;
      break;
    }
    retained[slot].node = copy;
    retained[slot].owner = owner;
    owner->refs++;
    nodes[at].copy = copy;
  }
  if (status == ACCEPTED) {
    *out = retain(nodes[0].copy);
    *validated_pairs = pair_count;
    *copied_nodes = count;
  }
  for (size_t i = 0; i < count; i++)
    release(nodes[i].copy);
  reservation_drop(owner);
  return status;
}

/* Independent oracle: count successful allocator requests, not planner terms.
 * Successful snapshots have no temporary heap allocations in this experiment.
 * Fixed traversal/observer storage is deliberately outside payload accounting.
 */
static Status snapshot(Ledger *ledger, Value *input, const Schema *schema,
                       Value **out, size_t *pairs, size_t *nodes) {
  size_t before = ledger->used;
  allocated_bytes = 0;
  Status status = snapshot_impl(ledger, input, schema, out, pairs, nodes);
  if (status == ACCEPTED) {
    assert(allocated_bytes > sizeof(Reservation));
    assert(ledger->used >= before && ledger->used - before == allocated_bytes);
  } else {
    assert(ledger->used == before && !*out);
  }
  return status;
}

static Value *text(const char *s) {
  return value_data(V_STR, (const uint8_t *)s, strlen(s));
}

#include "binding.h"
#include "typed_view.h"
#include "typed_saved.h"

int main(int argc, char **argv) {
  if (argc == 3 && !strcmp(argv[1], "typed"))
    return typed_saved_probe(argv[2]);
  if (argc == 4)
    return binding_probe(argv[1], argv[2], argv[3]);
  if (argc != 1)
    return 2;
  typed_view_probe();
  Ledger *ledger = calloc(1, sizeof(*ledger));
  assert(ledger);
  *ledger = (Ledger){1, 0, 1024 * 1024, false};
  Schema plain = {.kind = V_STR}, nonempty = {.kind = V_STR, .nonempty = true};
  char *names[] = {"plain", "required"};
  const Schema *fields[] = {&plain, &nonempty};
  Schema record = {V_RECORD, false, "Context", 2, names, fields};
  Value *empty = text(""), *items[] = {empty, empty};
  Value *input = named_value(V_RECORD, "Context", names, items, 2), *copy;
  size_t pairs, nodes;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == MISMATCH);
  fields[0] = &nonempty;
  fields[1] = &plain;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == MISMATCH);
  assert(!ledger->used);
  release(input);
  release(empty);
  Value *shared = text("worker_handler");
  items[0] = items[1] = shared;
  input = named_value(V_RECORD, "Context", names, items, 2);
  release(shared);
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == ACCEPTED);
  assert(pairs == 3 && nodes == 2 && copy != input);
  assert(copy->as.named.values[0] == copy->as.named.values[1]);
  size_t charge = ledger->used;
  fields[0] = &plain;
  fields[1] = &nonempty;
  Value *second;
  /* One live snapshot consumes the independently measured allocation total. */
  ledger->limit = 2 * charge - 1;
  assert(snapshot(ledger, input, &record, &second, &pairs, &nodes) == LIMIT);
  assert(!allocated_bytes && ledger->used == charge);
  ledger->limit = 2 * charge;
  assert(snapshot(ledger, input, &record, &second, &pairs, &nodes) == ACCEPTED);
  assert(pairs == 3 && nodes == 2 && second != copy &&
         ledger->used == 2 * charge);
  release(second);
  assert(ledger->used == charge);
  ledger->limit = 1024 * 1024;
  Value *field = retain(copy->as.named.values[0]);
  release(copy);
  release(input);
  assert(ledger->used == charge && field->refs == 1);
  Value *derived = value_sequence(V_ARRAY, &field, 1);
  Value *state = value_new(V_STATE);
  assert(derived && state);
  state->as.state.payload = retain(field);
  release(field);
  assert(ledger->used == charge);
  release(derived);
  assert(ledger->used == charge);
  release(state);
  assert(!ledger->used);

  /* Reverse the release order: the derived array must be the final owner. */
  shared = text("array last");
  items[0] = items[1] = shared;
  input = named_value(V_RECORD, "Context", names, items, 2);
  release(shared);
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == ACCEPTED);
  charge = ledger->used;
  field = copy->as.named.values[0];
  derived = value_sequence(V_ARRAY, &field, 1);
  state = value_new(V_STATE);
  assert(derived && state);
  state->as.state.payload = retain(field);
  release(copy);
  release(input);
  release(state);
  assert(ledger->used == charge && derived->as.sequence.items[0]->refs == 1);
  release(derived);
  assert(!ledger->used);

  /* Every allocation in real Value constructors is failed in turn. */
  shared = text("retained");
  items[0] = items[1] = shared;
  input = named_value(V_RECORD, "Context", names, items, 2);
  release(shared);
  attempts = 0;
  fail_at = 0;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == ACCEPTED);
  size_t allocations = attempts;
  size_t exact_bytes = allocated_bytes;
  release(copy);
  ledger->limit = exact_bytes - 1;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == LIMIT);
  assert(!allocated_bytes);
  ledger->limit = exact_bytes;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == ACCEPTED);
  assert(ledger->used == exact_bytes);
  release(copy);
  ledger->limit = 1024 * 1024;
  for (size_t i = 1; i <= allocations; i++) {
    attempts = 0;
    fail_at = i;
    assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) ==
           NO_MEMORY);
    assert(!copy && !ledger->used && ledger->refs == 1);
  }
  fail_at = 0;
  ledger->limit = 1;
  assert(snapshot(ledger, input, &record, &copy, &pairs, &nodes) == LIMIT);
  ledger->limit = 1024 * 1024;
  Schema wrong = record;
  wrong.name = "OtherContext";
  assert(snapshot(ledger, input, &wrong, &copy, &pairs, &nodes) == MISMATCH);
  release(input);

  const Schema *element[] = {&plain};
  Schema array = {V_ARRAY, false, NULL, 1, NULL, element};
  Value *prefix = value_sequence(V_ARRAY, NULL, 0), *last = NULL;
  for (size_t i = 0; i < 7; i++) {
    Value *item = text("small"), *next = value_array_append(prefix, item);
    release(item);
    release(prefix);
    prefix = next;
  }
  uint8_t *large_bytes = malloc(1024 * 1024);
  assert(large_bytes);
  memset(large_bytes, 'x', 1024 * 1024);
  Value *large = value_data(V_STR, large_bytes, 1024 * 1024);
  free(large_bytes);
  last = value_array_append(prefix, large);
  assert(prefix && last &&
         prefix->as.sequence.storage == last->as.sequence.storage);
  assert(snapshot(ledger, prefix, &array, &copy, &pairs, &nodes) == ACCEPTED);
  assert(!copy->as.sequence.storage && children(copy) == 7);
  assert(ledger->used < 4096); /* The 1 MiB hidden suffix was not copied. */
  release(last);
  release(large);
  release(prefix);
  field = retain(copy->as.sequence.items[0]);
  release(copy);
  charge = ledger->used;
  ledger
      ->refs++; /* Independent observer survives simulated service teardown. */
  ledger->closed = true;
  ledger_drop(ledger);
  assert(charge && ledger->used == charge);
  assert(snapshot(ledger, field, &plain, &copy, &pairs, &nodes) == CLOSED);
  release(field);
  assert(!ledger->used);
  ledger->closed = false; /* Separate tests reuse the observer-owned ledger. */
  const Schema *recursive_element[] = {NULL};
  Schema recursive = {V_ARRAY, false, NULL, 1, NULL, recursive_element};
  recursive_element[0] = &recursive;
  Value *cyclic = value_sequence(V_ARRAY, NULL, 0);
  assert(cyclic);
  free(cyclic->as.sequence.items);
  cyclic->as.sequence.items = malloc(sizeof(Value *));
  assert(cyclic->as.sequence.items);
  cyclic->as.sequence.count = 1;
  cyclic->as.sequence.items[0] = retain(cyclic);
  assert(snapshot(ledger, cyclic, &recursive, &copy, &pairs, &nodes) == CYCLE);
  cyclic->as.sequence.count = 0;
  release(cyclic);
  release(cyclic);
  shared = text("wide");
  Value *wide_items[FIELDS + 1];
  for (size_t i = 0; i < FIELDS + 1; i++)
    wide_items[i] = shared;
  Value *wide = value_sequence(V_ARRAY, wide_items, FIELDS + 1);
  assert(snapshot(ledger, wide, &array, &copy, &pairs, &nodes) == LIMIT);
  release(wide);
  release(shared);
  assert(!ledger->used);
  ledger_drop(ledger);
  for (size_t i = 0; i < NODES; i++)
    assert(!retained[i].node);
  printf("payload prototype: alias lifetime, schema pairs, hidden backing, "
         "cycles, limits, closed ledger and %zu allocation failures passed\n",
         allocations);
}
