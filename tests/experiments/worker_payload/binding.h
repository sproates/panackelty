/* Included only by the opt-in native probe, after its snapshot implementation.
 * An external trusted-owner pin selects exact artifact+descriptor bytes.
 * Matching a pin is NOT proof that arbitrary metadata describes a program. */
#include "decode.h"
#include "utf8.h"
#include "verify.h"
#include "vm.h"
#include <openssl/evp.h>

typedef struct {
  const uint8_t *data;
  size_t size, at;
  bool valid;
} Reader;
typedef struct {
  Schema schema;
  uint8_t identity[4096];
  size_t identity_size;
  char name[256], field_names[FIELDS][256];
  char *names[FIELDS];
  const Schema *children[FIELDS];
} Descriptor;
typedef struct {
  Program *program;
  Function *handler, *factory;
  const Schema *schema;
} Binding;

static unsigned read_byte(Reader *r) {
  if (!r->valid || r->at == r->size) {
    r->valid = false;
    return 0;
  }
  return r->data[r->at++];
}
static uint32_t read_count(Reader *r) {
  uint32_t n = 0;
  for (size_t i = 0; i < 4; i++)
    n = (n << 8) | read_byte(r);
  return n;
}
static bool read_text(Reader *r, char *out, size_t capacity) {
  size_t n = read_count(r);
  if (!r->valid || n >= capacity || n > r->size - r->at ||
      memchr(r->data + r->at, 0, n) || !utf8(r->data + r->at, n)) {
    r->valid = false;
    return false;
  }
  memcpy(out, r->data + r->at, n);
  out[n] = 0;
  r->at += n;
  return true;
}

static bool identity_valid(Reader *r, size_t depth, unsigned *root_kind,
                           char *root_name) {
  if (!depth)
    return false;
  unsigned kind = read_byte(r);
  char text[256];
  if (kind == 1) {
    unsigned package = read_byte(r);
    if (package > 2)
      return false;
    if (package == 1 && (!read_text(r, text, sizeof(text)) || !text[0] ||
                         !read_text(r, text, sizeof(text)) || !text[0]))
      return false;
    if (!read_text(r, text, sizeof(text)) || !text[0])
      return false;
  } else if (kind != 0)
    return false;
  if (!read_text(r, text, sizeof(text)) || !text[0])
    return false;
  size_t arguments = read_count(r);
  if (arguments > FIELDS)
    return false;
  if (root_kind)
    *root_kind = kind;
  if (root_name)
    strcpy(root_name, text);
  for (size_t i = 0; i < arguments; i++)
    if (!identity_valid(r, depth - 1, NULL, NULL))
      return false;
  return r->valid;
}

static const Schema *read_descriptor(Reader *r, Descriptor *nodes, size_t *used,
                                     size_t depth) {
  if (!depth || *used == NODES) {
    r->valid = false;
    return NULL;
  }
  Descriptor *node = &nodes[(*used)++];
  size_t n = read_count(r);
  if (!r->valid || !n || n > sizeof(node->identity) || n > r->size - r->at) {
    r->valid = false;
    return NULL;
  }
  memcpy(node->identity, r->data + r->at, n);
  node->identity_size = n;
  r->at += n;
  Reader identity = {node->identity, n, 0, true};
  unsigned kind;
  char name[256];
  if (!identity_valid(&identity, 32, &kind, name) ||
      identity.at != identity.size) {
    r->valid = false;
    return NULL;
  }
  unsigned tag = read_byte(r);
  if (tag == 0) {
    /* Canonical Str identity has no generic arguments. */
    if (kind != 0 || strcmp(name, "Str") || n != 12) {
      r->valid = false;
      return NULL;
    }
    node->schema.kind = V_STR;
  } else if (tag == 1 && kind == 1) {
    if (!read_text(r, node->name, sizeof(node->name)) || !node->name[0])
      return NULL;
    size_t count = read_count(r);
    if (!r->valid || count > FIELDS) {
      r->valid = false;
      return NULL;
    }
    node->schema = (Schema){V_RECORD, false,       node->name,
                            count,    node->names, node->children};
    for (size_t i = 0; i < count; i++) {
      if (!read_text(r, node->field_names[i], sizeof(node->field_names[i])) ||
          !node->field_names[i][0]) {
        r->valid = false;
        return NULL;
      }
      for (size_t j = 0; j < i; j++)
        if (!strcmp(node->field_names[i], node->field_names[j])) {
          r->valid = false;
          return NULL;
        }
      node->names[i] = node->field_names[i];
      node->children[i] = read_descriptor(r, nodes, used, depth - 1);
      if (!node->children[i]) {
        r->valid = false;
        return NULL;
      }
    }
  } else {
    r->valid = false;
    return NULL;
  }
  return r->valid ? &node->schema : NULL;
}

static uint8_t *read_file(const char *path, size_t maximum, size_t *length) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  if (fseek(f, 0, SEEK_END)) {
    fclose(f);
    return NULL;
  }
  long size = ftell(f);
  if (size <= 0 || (unsigned long)size > maximum || fseek(f, 0, SEEK_SET)) {
    fclose(f);
    return NULL;
  }
  uint8_t *data = malloc((size_t)size);
  bool ok = data && fread(data, 1, (size_t)size, f) == (size_t)size;
  if (fclose(f))
    ok = false;
  if (!ok) {
    free(data);
    return NULL;
  }
  *length = (size_t)size;
  return data;
}

static bool pinned(const uint8_t *code, size_t code_size, const uint8_t *schema,
                   size_t schema_size, const char *expected) {
  if (strlen(expected) != 64)
    return false;
  EVP_MD_CTX *ctx = EVP_MD_CTX_new();
  if (!ctx)
    return false;
  bool ok = EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1;
  const uint8_t *parts[] = {code, schema};
  size_t sizes[] = {code_size, schema_size};
  for (size_t i = 0; ok && i < 2; i++) {
    uint32_t n = (uint32_t)sizes[i];
    uint8_t length[] = {n >> 24, n >> 16, n >> 8, n};
    ok = EVP_DigestUpdate(ctx, length, 4) == 1 &&
         EVP_DigestUpdate(ctx, parts[i], sizes[i]) == 1;
  }
  uint8_t digest[32];
  unsigned length = 0;
  ok = ok && EVP_DigestFinal_ex(ctx, digest, &length) == 1 && length == 32;
  EVP_MD_CTX_free(ctx);
  if (!ok)
    return false;
  char hex[65];
  for (size_t i = 0; i < 32; i++)
    snprintf(hex + i * 2, 3, "%02x", digest[i]);
  return !strcmp(hex, expected);
}

static Value *bounded_call(VM *vm, Function *fn, Value **args) {
  const char *error = NULL;
  VMExecution *execution =
      vm_execution_create(vm, fn, args, NULL, NULL, &error);
  if (!execution)
    return NULL;
  Value *result = NULL;
  if (vm_execution_advance(execution, 10000) == VM_COMPLETED)
    result = retain(vm_execution_result(execution));
  assert(vm_execution_destroy(execution));
  return result;
}

/* Native owner chooses the binding once. A send cannot choose another schema.
 */
static Status binding_copy(const Binding *binding, Program *program,
                           Ledger *ledger, Value *input, Value **output) {
  *output = NULL;
  if (binding->program != program)
    return MISMATCH;
  size_t pairs, nodes;
  return snapshot(ledger, input, binding->schema, output, &pairs, &nodes);
}

static int binding_probe(const char *artifact, const char *schema_path,
                         const char *pin) {
  size_t code_size = 0, schema_size = 0;
  uint8_t *code = read_file(artifact, MAX_ARTIFACT, &code_size);
  uint8_t *bytes = read_file(schema_path, 65536, &schema_size);
  if (!code || !bytes || !pinned(code, code_size, bytes, schema_size, pin)) {
    free(code);
    free(bytes);
    fprintf(stderr, "binding rejected: owner pin\n");
    return 2;
  }
  Program program = {0};
  const char *error = NULL;
  bool decoded = decode(code, code_size, &program, &error);
  if (!decoded || !verify(&program, &error)) {
    free(code);
    free(bytes);
    free_program(&program);
    fprintf(stderr, "binding rejected: bytecode %s\n",
            decoded ? "verification" : "decoding");
    return 3;
  }
  free(code);
  Descriptor *nodes = calloc(NODES, sizeof(*nodes));
  assert(nodes);
  Reader reader = {bytes, schema_size, 0, true};
  Binding bindings[2] = {0};
  size_t used = 0;
  bool valid = read_count(&reader) == 2;
  for (size_t i = 0; valid && i < 2; i++) {
    char handler[256], factory[256];
    valid = read_text(&reader, handler, sizeof(handler)) &&
            read_text(&reader, factory, sizeof(factory));
    if (!valid)
      break;
    bindings[i] = (Binding){&program, program_function(&program, handler),
                            program_function(&program, factory),
                            read_descriptor(&reader, nodes, &used, 16)};
    Function *h = bindings[i].handler, *f = bindings[i].factory;
    valid = h && f && h->pure && f->pure && h->param_count == 1 &&
            !f->param_count && bindings[i].schema;
  }
  valid = valid && reader.valid && reader.at == reader.size &&
          bindings[0].handler != bindings[1].handler;
  free(bytes);
  if (!valid) {
    free(nodes);
    free_program(&program);
    fprintf(stderr, "binding rejected: descriptor\n");
    return 4;
  }
  VM vm = {.program = &program};
  Ledger *ledger = calloc(1, sizeof(*ledger));
  assert(ledger);
  *ledger = (Ledger){1, 0, 1024 * 1024, false};
  Value *inputs[2] = {bounded_call(&vm, bindings[0].factory, NULL),
                      bounded_call(&vm, bindings[1].factory, NULL)};
  assert(inputs[0] && inputs[1]);
  for (size_t i = 0; i < 2; i++) {
    Value *copy = NULL;
    Program other = {0};
    assert(binding_copy(&bindings[i], &other, ledger, inputs[i], &copy) ==
           MISMATCH);
    assert(binding_copy(&bindings[i], &program, ledger, inputs[1 - i], &copy) ==
           MISMATCH);
    assert(!ledger->used);
    assert(binding_copy(&bindings[i], &program, ledger, inputs[i], &copy) ==
           ACCEPTED);
    Value *result = bounded_call(&vm, bindings[i].handler, &copy);
    assert(result && result->kind == V_RECORD && result->as.named.count == 2);
    assert(!strcmp(result->as.named.names[0], "tag") &&
           !strcmp(result->as.named.names[1], "payload"));
    Value *tag = result->as.named.values[0],
          *payload = result->as.named.values[1];
    const char *expected = i == 0 ? "catalogue-handler" : "product-handler";
    assert(tag && tag->kind == V_STR &&
           tag->as.bytes.length == strlen(expected) &&
           !memcmp(tag->as.bytes.data, expected, strlen(expected)));
    assert(payload == copy && value_equal(payload, inputs[i]) == VALUE_EQUAL);
    release(copy);
    assert(ledger->used);
    release(result);
    assert(!ledger->used);
  }
  release(inputs[0]);
  release(inputs[1]);
  ledger_drop(ledger);
  free(nodes);
  free_program(&program);
  puts("bound descriptor: saved factories, wrong-context rejection, typed "
       "handlers and snapshot accounting passed");
  return 0;
}
