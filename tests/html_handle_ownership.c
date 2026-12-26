#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "snapshot.h"
#include "render.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Value *field(Value *value, const char *name)
{
    assert(value && value->kind == V_RECORD);
    for (size_t i = 0; i < value->as.named.count; i++)
        if (!strcmp(value->as.named.names[i], name)) return value->as.named.values[i];
    assert(!"missing field");
    return NULL;
}

int main(int argc, char **argv)
{
    assert(argc == 2 || argc == 3);
    fault_reset(0);
    size_t baseline = fault_live();
    FILE *file = fopen(argv[1], "rb"); assert(file);
    assert(!fseek(file, 0, SEEK_END));
    long length = ftell(file); assert(length > 0 && length < MAX_ARTIFACT);
    rewind(file);
    uint8_t *bytes = malloc((size_t)length); assert(bytes);
    assert(fread(bytes, 1, (size_t)length, file) == (size_t)length);
    fclose(file);
    Program program = {0}; const char *error = NULL;
    assert(decode(bytes, (size_t)length, &program, &error) && verify(&program, &error));
    VM vm = {.program = &program};
    Function *entry = program_function(&program, argc == 3 ? argv[2] : "main");
    assert(entry);
    Value *result = execute(&vm, entry, NULL);
    if (vm.error) fprintf(stderr, "%s\n", vm.error);
    assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok"));
    Value *evidence = result->as.named.values[0];
    Value *first = retain(field(evidence, "first"));
    Value *tree = field(first, "tree");
    assert(tree == field(field(evidence, "document"), "tree"));
    assert(tree == field(field(evidence, "second"), "tree"));
    Value *handles = field(evidence, "handles");
    assert(handles->kind == V_ARRAY && handles->as.sequence.count == 25);
    for (size_t i = 0; i < handles->as.sequence.count; i++)
        assert(field(handles->as.sequence.items[i], "tree") == tree);
    Value *text = retain(field(evidence, "text"));
    Value *attribute = retain(field(evidence, "attribute"));
    assert(text->kind == V_STR && text->as.bytes.length == 4 && !memcmp(text->as.bytes.data, "tiny", 4));
    assert(attribute->kind == V_STR && attribute->as.bytes.length == 4);

    VMSnapshotBudget *budget = vm_snapshot_budget_create(64 * 1024 * 1024, 4096, 1048576);
    assert(budget);
    Value *copy = NULL, *other = NULL;
    VMSchemaHandle *handle_type = NULL;
    assert(vm_schema_record_field(value_schema(evidence), 3, &handle_type) == SCHEMA_OK);
    /* Retaining a larger tree is allowed locally; transport still obeys the
     * existing snapshot limits and must release a failed reservation. */
    assert(vm_snapshot_create(budget, handle_type, handles, &copy) == SNAPSHOT_LIMIT);
    assert(!copy && vm_snapshot_budget_used(budget) == 0);
    Value *transport = field(evidence, "transport");
    VMSnapshotStatus status = vm_snapshot_create(budget, handle_type, transport, &copy);
    if (status != SNAPSHOT_OK) fprintf(stderr, "snapshot status: %d\n", (int)status);
    assert(status == SNAPSHOT_OK);
    size_t one_message = vm_snapshot_budget_used(budget);
    assert(one_message > 0);
    Value *copied_tree = field(copy->as.sequence.items[0], "tree");
    assert(copied_tree != field(transport->as.sequence.items[0], "tree"));
    for (size_t i = 1; i < copy->as.sequence.count; i++)
        assert(field(copy->as.sequence.items[i], "tree") == copied_tree);
    assert(vm_snapshot_create(budget, handle_type, transport, &other) == SNAPSHOT_OK);
    assert(field(other->as.sequence.items[0], "tree") != copied_tree);
    assert(vm_snapshot_budget_used(budget) == 2 * one_message);
    release(copy); release(other);
    vm_schema_handle_release(handle_type);
    assert(vm_snapshot_budget_used(budget) == 0);
    vm_snapshot_budget_release(budget);

    release(result);
    free_program(&program);
    free(bytes);
    size_t with_tree = fault_live();
    bool matches = false;
    assert(vm_schema_runtime_check(value_schema(first), first, &matches) == SCHEMA_OK && matches);
    release(first);
    size_t detached = fault_live();
    assert(with_tree > detached + 100);
    assert(text->as.bytes.length == 4 && !memcmp(text->as.bytes.data, "tiny", 4));
    /* Small extracts own only their strings, not a tree or a large input view. */
    assert(detached <= baseline + 8);
    release(text); release(attribute);
    assert(fault_live() == baseline);
    printf("HTML ownership: shared tree, retained handle, detached extracts, final release; snapshots %zu bytes per message\n", one_message);
    return 0;
}
