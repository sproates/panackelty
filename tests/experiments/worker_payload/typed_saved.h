/* Consume only this experiment's owner-selected compiler output. Ordinary v9
 * records/strings remain forgeable: this is not production type verification.
 */
static bool typed_text(Value *value, const char *expected) {
  return value && value->kind == V_STR &&
         value->as.bytes.length == strlen(expected) &&
         !memcmp(value->as.bytes.data, expected, strlen(expected));
}
static Value *typed_payload(Value *view, const char *identity) {
  if (!view || view->kind != V_RECORD ||
      strcmp(view->as.named.name, "$Typed") || view->as.named.count != 2 ||
      strcmp(view->as.named.names[0], "identity") ||
      strcmp(view->as.named.names[1], "payload") ||
      !typed_text(view->as.named.values[0], identity))
    return NULL;
  return view->as.named.values[1];
}
static int typed_saved_probe(const char *artifact) {
  size_t length = 0;
  uint8_t *bytes = read_file(artifact, MAX_ARTIFACT, &length);
  Program program = {0};
  const char *error = NULL;
  if (!bytes || !decode(bytes, length, &program, &error) ||
      !verify(&program, &error)) {
    free(bytes);
    free_program(&program);
    return 3;
  }
  free(bytes);
  VM vm = {.program = &program};
  Function *factory = program_function(&program, "make");
  Function *forwarded = program_function(&program, "forwarded");
  Function *equality = program_function(&program, "aliases_equal");
  assert(factory && factory->param_count == 2 && forwarded &&
         forwarded->param_count == 1 && equality);
  Value *equal = bounded_call(&vm, equality, NULL);
  assert(equal && equal->kind == V_BOOL && equal->as.boolean);
  release(equal);
  const char *roots[] = {"make_nat",    "make_int",     "make_product",
                         "via_binding", "via_argument", "via_return"};
  const char *identities[] = {"Catalogue[Nat]",     "Catalogue[Int]",
                              "Catalogue[Product]", "Catalogue[Int]",
                              "Catalogue[Int]",     "Catalogue[Int]"};
  ViewType types[] = {CATALOGUE_NAT, CATALOGUE_INT, CATALOGUE_PRODUCT,
                      CATALOGUE_INT, CATALOGUE_INT, CATALOGUE_INT};
  Ledger *metadata = calloc(1, sizeof(*metadata)),
         *payload = calloc(1, sizeof(*payload));
  assert(metadata && payload);
  *metadata = (Ledger){1, 0, 1024 * 1024, false};
  *payload = (Ledger){1, 0, 1024 * 1024, false};
  ViewUniverse *u = universe_new(metadata);
  assert(u);
  TypedView *retained_view = NULL;
  for (size_t i = 0; i < 6; i++) {
    Function *fn = program_function(&program, roots[i]);
    assert(fn && !fn->param_count && fn->pure);
    Value *result = bounded_call(&vm, fn, NULL);
    Value *data = typed_payload(result, identities[i]);
    assert(data && data->kind == V_RECORD && data->as.named.count == 1 &&
           typed_text(data->as.named.values[0], "catalogue"));
    TypedView *view = view_construct(u, types[i], payload, data);
    assert(view);
    TypedView *received = view_admit(u, types[i], payload, view);
    assert(received && received->type == types[i]);
    assert(!view_admit(
        u, types[i] == CATALOGUE_NAT ? CATALOGUE_INT : CATALOGUE_NAT, payload,
        view));
    view_drop(view);
    if (i == 0) {
      Function *pass = program_function(&program, "pass");
      Function *widen = program_function(&program, "$widen");
      assert(pass && pass->param_count == 2 && widen &&
             widen->param_count == 1);
      Value *token = text(identities[i]), *args[] = {result, token};
      Value *same = bounded_call(&vm, pass, args);
      assert(same == result); /* Generic identity preserves the actual view. */
      release(same);
      release(token);
      Value *wide = bounded_call(&vm, widen, &result);
      assert(typed_payload(wide, "Catalogue[Int]") == data);
      assert(typed_payload(result, "Catalogue[Nat]") == data);
      assert(value_equal(typed_payload(wide, "Catalogue[Int]"), data) ==
             VALUE_EQUAL);
      assert(!bounded_call(&vm, widen,
                           &wide)); /* Int-to-Int is not this Nat conversion. */
      release(wide);
      retained_view = received;
    } else {
      view_drop(received);
    }
    release(result);
  }
  free_program(&program);
  universe_drop(u);
  assert(retained_view && metadata->used && payload->used);
  assert(!strcmp(retained_view->universe->record.name, "Catalogue"));
  view_drop(retained_view);
  assert(!metadata->used && !payload->used);
  ledger_drop(metadata);
  ledger_drop(payload);
  puts("saved typed lowering: generic construction, generic passage, "
       "binding/argument/return widening and native admission passed");
  return 0;
}
