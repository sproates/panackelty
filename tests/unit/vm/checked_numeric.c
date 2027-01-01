/* Private numeric predicate: exact classification and runtime type defence. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "builtins.h"
#include "numeric.h"
#include "vm.h"
#include <assert.h>
#include <string.h>

static void integral(const char *digits, int sign, const char *denominator, bool expected)
{
    PnBigInt n = {0}, d = {0};
    const char *error = NULL;
    assert(pn_big_from_digits(&n, digits, strlen(digits), sign));
    assert(pn_big_from_digits(&d, denominator, strlen(denominator), 1));
    Value *input = value_rat(&n, &d, &error);
    assert(input && !error);
    Value *arguments[] = {input};
    VM vm = {0};
    Value *result = builtin_call(&vm, "numeric_is_integral", arguments);
    assert(result && !vm.error && result->kind == V_BOOL);
    assert(result->as.boolean == expected && input->refs == 1);
    release(result);
    release(input);
    pn_big_free(&n);
    pn_big_free(&d);
}

void checked_numeric_contracts(void)
{
    const Builtin *entry = builtin("numeric_is_integral");
    assert(entry && entry->pure && entry->arity == 1);
    integral("0", 1, "3", true);
    integral("6", 1, "2", true);
    integral("3", -1, "1", true);
    integral("3", -1, "2", false);
    integral("184467440737095516160000000000000000000000000001", 1, "1", true);
    integral("184467440737095516160000000000000000000000000001", 1, "2", false);
    Value *invalid[] = {value_size(3), value_bool(true), value_unit(),
        value_data(V_STR, (const uint8_t *)"3", 1)};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        VM vm = {0};
        Value *arguments[] = {invalid[i]};
        assert(!builtin_call(&vm, "numeric_is_integral", arguments));
        assert(vm.error && strstr(vm.error, "requires Rat"));
        release(invalid[i]);
    }
}
