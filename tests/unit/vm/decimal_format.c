/* Exact formatting contracts, including bytecode operands that bypass source types. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "builtins.h"
#include "numeric.h"
#include "vm.h"
#include "verify.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

static Value *decimal(const char *digits, int exponent, int sign)
{
    PnBigInt coefficient = {0};
    assert(pn_big_from_digits(&coefficient, digits, strlen(digits), sign));
    Value *value = value_decimal(&coefficient, exponent);
    assert(value);
    pn_big_free(&coefficient);
    return value;
}

static void expect(Value *value, size_t places, size_t mode, const char *expected)
{
    VM vm = {0};
    Value *arguments[] = {value, value_size(places), value_size(mode)};
    Value *text = builtin_call(&vm, "format_decimal_numeric", arguments);
    assert(text && !vm.error && text->kind == V_STR);
    assert(text->as.bytes.length == strlen(expected));
    assert(!memcmp(text->as.bytes.data, expected, strlen(expected)));
    assert(value->refs == 1);
    release(text);
    release(arguments[1]);
    release(arguments[2]);
}

void decimal_format_contracts(void)
{
    const Builtin *entry = builtin("format_decimal_numeric");
    assert(entry && entry->pure && entry->arity == 3);
    char *parameters[] = {"value", "places", "mode"};
    Instruction code[] = {{.op = OP_LOAD, .name = "value"},
        {.op = OP_LOAD, .name = "places"}, {.op = OP_LOAD, .name = "mode"},
        {.op = OP_CALL, .name = "format_decimal_numeric", .arity = 3}, {.op = OP_RETURN}};
    Instruction main_code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}},
        {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "main", .ins = main_code, .ins_count = 2, .pure = true},
        {.name = "render", .params = parameters, .param_count = 3,
         .ins = code, .ins_count = 5, .pure = true}
    };
    Program program = {.functions = functions, .count = 2};
    const char *verify_error = NULL;
    assert(verify(&program, &verify_error) && !verify_error);
    code[3].arity = 2;
    assert(!verify(&program, &verify_error) && verify_error);
    const char *positive[] = {"1.24", "1.25", "1.24", "1.24", "1.25"};
    const char *negative[] = {"-1.24", "-1.25", "-1.24", "-1.25", "-1.24"};
    for (size_t mode = 0; mode < 5; mode++) {
        Value *value = decimal("1245", -3, 1);
        expect(value, 2, mode, positive[mode]);
        release(value);
        value = decimal("1245", -3, -1);
        expect(value, 2, mode, negative[mode]);
        release(value);
    }
    const char *coefficients[] = {"1244", "1246", "1255", "1200", "0", "4"};
    const char *rounded[][5] = {
        {"1.24", "1.24", "1.24", "1.24", "1.25"},
        {"1.25", "1.25", "1.24", "1.24", "1.25"},
        {"1.26", "1.26", "1.25", "1.25", "1.26"},
        {"1.20", "1.20", "1.20", "1.20", "1.20"},
        {"0.00", "0.00", "0.00", "0.00", "0.00"},
        {"0.00", "0.00", "0.00", "0.00", "0.01"}
    };
    for (size_t row = 0; row < 6; row++) {
        for (size_t mode = 0; mode < 5; mode++) {
            Value *value = decimal(coefficients[row], -3, 1);
            expect(value, 2, mode, rounded[row][mode]);
            release(value);
            value = decimal(coefficients[row], -3, -1);
            size_t opposite = mode == 3 ? 4 : mode == 4 ? 3 : mode;
            const char *magnitude = rounded[row][opposite];
            char negative_text[16] = "-";
            strcat(negative_text, magnitude);
            expect(value, 2, mode, !strcmp(magnitude, "0.00") ? magnitude : negative_text);
            release(value);
        }
    }
    Value *value = decimal("9995", -3, 1);
    expect(value, 2, 0, "10.00");
    release(value);
    value = decimal("5", -3, -1);
    expect(value, 2, 0, "0.00");
    expect(value, 2, 1, "-0.01");
    expect(value, 2, 3, "-0.01");
    release(value);
    value = decimal("1", INT_MIN, -1);
    expect(value, 2, 0, "0.00");
    expect(value, 2, 3, "-0.01");
    release(value);
    value = decimal("0", INT_MAX, -1);
    expect(value, 0, 0, "0");
    release(value);
    value = decimal("123456789012345678901234567890", 3, -1);
    expect(value, 2, 0, "-123456789012345678901234567890000.00");
    release(value);
    value = value_size(42);
    expect(value, 0, 0, "42");
    char thousand[1004];
    memcpy(thousand, "42.", 3);
    memset(thousand + 3, '0', 1000);
    thousand[1003] = '\0';
    expect(value, 1000, 0, thousand);
    release(value);
    PnBigInt numerator = {0}, denominator = {0};
    assert(pn_big_from_u64(&numerator, 1) && pn_big_from_u64(&denominator, 3));
    const char *error = NULL;
    value = value_rat(&numerator, &denominator, &error);
    assert(value && !error);
    expect(value, 8, 0, "0.33333333");
    expect(value, 8, 4, "0.33333334");
    release(value);
    pn_big_free(&numerator);
    pn_big_free(&denominator);

    assert(pn_big_from_u64(&numerator, 249) && pn_big_from_u64(&denominator, 200));
    for (int sign = -1; sign <= 1; sign += 2) {
        numerator.sign = sign;
        value = value_rat(&numerator, &denominator, &error);
        assert(value && !error);
        for (size_t mode = 0; mode < 5; mode++) {
            expect(value, 2, mode, sign < 0 ? negative[mode] : positive[mode]);
        }
        release(value);
    }
    pn_big_free(&numerator);
    pn_big_free(&denominator);

    Value *arguments[] = {value_size(1), value_size(2), value_size(0)};
    for (size_t slot = 0; slot < 3; slot++) {
        Value *saved = arguments[slot];
        arguments[slot] = value_data(V_STR, (const uint8_t *)"bad", 3);
        VM vm = {0};
        assert(!builtin_call(&vm, "format_decimal_numeric", arguments) && vm.error);
        release(arguments[slot]);
        arguments[slot] = saved;
    }
    release(arguments[1]);
    arguments[1] = value_size(1001);
    VM vm = {0};
    assert(!builtin_call(&vm, "format_decimal_numeric", arguments) && vm.error);
    release(arguments[1]);
    arguments[1] = value_size(2);
    release(arguments[2]);
    arguments[2] = value_size(5);
    vm = (VM){0};
    assert(!builtin_call(&vm, "format_decimal_numeric", arguments) && vm.error);
    for (size_t i = 0; i < 3; i++) release(arguments[i]);
}
