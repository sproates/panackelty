/* Native-only representation experiment. The three types and one conversion are
 * fixture policy, NOT a compiler exporter, artifact verifier or source cast
 * API. */
typedef enum { CATALOGUE_NAT, CATALOGUE_INT, CATALOGUE_PRODUCT } ViewType;
typedef struct {
  size_t refs;
  Ledger *budget;
  Schema text, record;
  char declaration[10], field[5];
  char *names[1];
  const Schema *fields[1];
} ViewUniverse;
typedef struct {
  ViewUniverse *universe;
  ViewType type;
  Value *value;
} TypedView;

static void *view_allocate(Ledger *budget, size_t size) {
  if (budget->closed || size > budget->limit - budget->used)
    return NULL;
  void *memory = observed_calloc(1, size);
  if (memory)
    budget->used += size;
  return memory;
}
static ViewUniverse *universe_new(Ledger *budget) {
  ViewUniverse *u = view_allocate(budget, sizeof(*u));
  if (!u)
    return NULL;
  u->refs = 1; /* Simulated loaded Program's reference. */
  u->budget = budget;
  budget->refs++;
  strcpy(u->declaration, "Catalogue");
  strcpy(u->field, "name");
  u->names[0] = u->field;
  u->text.kind = V_STR;
  u->fields[0] = &u->text;
  u->record = (Schema){V_RECORD, false, u->declaration, 1, u->names, u->fields};
  return u;
}
static void universe_drop(ViewUniverse *u) {
  if (--u->refs)
    return;
  Ledger *budget = u->budget;
  assert(budget->used >= sizeof(*u));
  budget->used -= sizeof(*u);
  free(u);
  ledger_drop(budget);
}
static bool view_type_valid(ViewType type) {
  return type == CATALOGUE_NAT || type == CATALOGUE_INT ||
         type == CATALOGUE_PRODUCT;
}
/* Borrows the payload; only checked construction/conversion calls this helper.
 */
static TypedView *view_wrap(ViewUniverse *u, ViewType type, Value *value) {
  TypedView *view = view_allocate(u->budget, sizeof(*view));
  if (!view)
    return NULL;
  *view = (TypedView){u, type, retain(value)};
  u->refs++;
  return view;
}
static void view_drop(TypedView *view) {
  if (!view)
    return;
  ViewUniverse *u = view->universe;
  release(view->value);
  assert(u->budget->used >= sizeof(*view));
  u->budget->used -= sizeof(*view);
  free(view);
  universe_drop(u);
}
/* Explicit native construction selects a NEW type after validating/copying
 * data. This must never be used to infer the type of an untagged source send.
 */
static TypedView *view_construct(ViewUniverse *u, ViewType type,
                                 Ledger *payload, Value *input) {
  if (!view_type_valid(type))
    return NULL;
  Value *copy = NULL;
  size_t pairs, nodes;
  if (snapshot(payload, input, &u->record, &copy, &pairs, &nodes) != ACCEPTED)
    return NULL;
  TypedView *view = view_wrap(u, type, copy);
  release(copy);
  return view;
}
static TypedView *view_convert(const TypedView *source, ViewType target) {
  if (!view_type_valid(target) ||
      (source->type != target &&
       !(source->type == CATALOGUE_NAT && target == CATALOGUE_INT)))
    return NULL;
  /* All three fixture instantiations have exactly one Str field and no guards.
   * No stored numeric data or refinement is erased by this phantom widening. */
  return view_wrap(source->universe, target, source->value);
}
static TypedView *view_admit(ViewUniverse *bound_universe, ViewType bound_type,
                             Ledger *payload, const TypedView *input) {
  if (input->universe != bound_universe || input->type != bound_type)
    return NULL;
  return view_construct(bound_universe, bound_type, payload, input->value);
}

static void typed_view_probe(void) {
  Ledger *metadata = calloc(1, sizeof(*metadata));
  Ledger *payload = calloc(1, sizeof(*payload));
  assert(metadata && payload);
  *metadata = (Ledger){1, 0, sizeof(ViewUniverse) - 1, false};
  *payload = (Ledger){1, 0, 1024 * 1024, false};
  assert(!universe_new(metadata) && !metadata->used);
  metadata->limit++;
  attempts = 0;
  fail_at = 1;
  assert(!universe_new(metadata) && !metadata->used && metadata->refs == 1);
  fail_at = 0;
  ViewUniverse *u = universe_new(metadata);
  assert(u && metadata->used == sizeof(*u));
  assert(!universe_new(metadata));
  metadata->limit = 1024 * 1024;
  Value *name = text("catalogue"), *items[] = {name};
  char *names[] = {"name"};
  Value *raw = named_value(V_RECORD, "Catalogue", names, items, 1);
  release(name);
  assert(raw);
  /* A valid identity cannot cover invalid stored data. */
  Value *invalid = text("not a record");
  assert(!view_construct(u, CATALOGUE_NAT, payload, invalid));
  release(invalid);
  assert(!payload->used);
  attempts = 0;
  TypedView *nat = view_construct(u, CATALOGUE_NAT, payload, raw);
  assert(nat);
  size_t construction_allocations = attempts;
  size_t before = metadata->used;
  size_t construction_payload = payload->used;
  for (size_t i = 1; i <= construction_allocations; i++) {
    attempts = 0;
    fail_at = i;
    assert(!view_construct(u, CATALOGUE_NAT, payload, raw));
    assert(metadata->used == before && u->refs == 2);
    assert(payload->used == construction_payload);
  }
  fail_at = 0;
  metadata->limit = before + sizeof(TypedView) - 1;
  assert(!view_convert(nat, CATALOGUE_INT) && metadata->used == before);
  metadata->limit++;
  TypedView *integer = view_convert(nat, CATALOGUE_INT);
  assert(integer && metadata->used == metadata->limit);
  assert(nat->type == CATALOGUE_NAT && integer->type == CATALOGUE_INT);
  assert(nat->value == integer->value);
  assert(value_equal(nat->value, integer->value) == VALUE_EQUAL);
  assert(!view_convert(integer, CATALOGUE_NAT));
  assert(!view_convert(nat, CATALOGUE_PRODUCT));
  metadata->limit = 1024 * 1024;
  /* Failure of the view allocation releases a newly copied payload too. */
  size_t payload_before = payload->used;
  attempts = 0;
  fail_at = 1;
  assert(!view_convert(nat, CATALOGUE_INT));
  assert(metadata->used == before + sizeof(TypedView));
  fail_at = 0;
  metadata->limit = metadata->used;
  assert(!view_construct(u, CATALOGUE_NAT, payload, raw));
  assert(payload->used == payload_before);
  metadata->limit = 1024 * 1024;
  ViewUniverse *other = universe_new(metadata);
  assert(other);
  assert(!view_admit(other, CATALOGUE_NAT, payload, nat));
  assert(!view_admit(u, CATALOGUE_INT, payload, nat));
  assert(!view_admit(u, CATALOGUE_PRODUCT, payload, integer));
  TypedView *sent_nat = view_admit(u, CATALOGUE_NAT, payload, nat);
  TypedView *sent_int = view_admit(u, CATALOGUE_INT, payload, integer);
  assert(sent_nat && sent_int);
  assert(sent_nat->value != nat->value && sent_int->value != integer->value);
  assert(sent_nat->type == CATALOGUE_NAT && sent_int->type == CATALOGUE_INT);
  assert(value_equal(sent_nat->value, sent_int->value) == VALUE_EQUAL);
  universe_drop(other);
  universe_drop(u); /* Program gone; views retain schemas and their budget. */
  view_drop(nat);
  view_drop(integer);
  view_drop(sent_nat);
  assert(metadata->used == sizeof(ViewUniverse) + sizeof(TypedView));
  metadata->limit = metadata->used + sizeof(ViewUniverse) - 1;
  assert(
      !universe_new(metadata)); /* Reload cannot evade retired-owner charge. */
  assert(!strcmp(sent_int->universe->record.name, "Catalogue"));
  assert(sent_int->value->as.named.count == 1);
  metadata->closed = true;
  assert(!view_convert(sent_int, CATALOGUE_INT));
  view_drop(sent_int);
  assert(!metadata->used && !payload->used);
  metadata->closed = false;
  other = universe_new(metadata);
  assert(other);
  universe_drop(other);
  release(raw);
  ledger_drop(metadata);
  ledger_drop(payload);
  puts("typed views: phantom widening, exact admission, schema lifetime, "
       "budgets and rollback passed");
}
