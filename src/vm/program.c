#include "program.h"
#include "schema.h"

#include <stdlib.h>
#include <string.h>

/* Decoded bytecode owns its names, constants, and instruction arrays. */

void free_program(Program *p)
{
    if (!p) {
        return;
    }
    for (size_t i = 0; p->functions && i < p->count; i++) {
        Function *f = &p->functions[i];
        free(f->name);
        for (size_t j = 0; f->params && j < f->param_count; j++) {
            free(f->params[j]);
        }
        free(f->params);
        for (size_t j = 0; f->ins && j < f->ins_count; j++) {
            Instruction *in = &f->ins[j];
            free(in->name);
            free(in->name2);
            if (in->op == OP_SCOPED_CALL || in->op == OP_TYPED_CALL || in->op == OP_TYPED_AWAIT_CALL || in->op == OP_TYPED_CLOSURE || in->op == OP_TYPED_TCP_AWAIT || in->op == OP_TYPED_HTTP_CALL || in->op == OP_TYPED_HOST_CALL) {
                free(in->type_arguments);
            } else {
                for (size_t k = 0; in->items && k < in->count; k++) free(in->items[k]);
                free(in->items);
            }
            pn_big_free(&in->constant.number);
            free(in->constant.text);
        }
        free(f->ins);
    }
    free(p->functions);
    vm_schema_owner_release(p->schema_owner);
    memset(p, 0, sizeof(*p));
}

Function *program_function(Program *p, const char *name)
{
    if (p->verified_function_order) {
        /* Use the order already checked by verify; unverified objects retain
         * linear lookup so malformed input is not assumed to be sorted. */
        size_t low = 0, high = p->count;
        while (low < high) {
            size_t middle = low + (high - low) / 2;
            int order = strcmp(name, p->functions[middle].name);
            if (order == 0) {
                return &p->functions[middle];
            }
            if (order < 0) {
                high = middle;
            } else {
                low = middle + 1;
            }
        }
        return NULL;
    }
    for (size_t i = 0; p->functions && i < p->count; i++) {
        if (!strcmp(name, p->functions[i].name)) {
            return &p->functions[i];
        }
    }
    return NULL;
}
