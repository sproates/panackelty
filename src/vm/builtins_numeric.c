#include "builtins_internal.h"
#include "numeric.h"
#include "value.h"

#include <stdlib.h>
#include <string.h>

/* Language numeric constructors and exact checked conversions. */

/* Round an exact nonnegative magnitude, keeping the original sign separately.
 * Decimal scaling uses digit positions: extreme exponents do not build a giant
 * power of ten just to discover that a tiny value rounds to zero. */
static Value *format_decimal_numeric(VM *vm, Value **a)
{
    REQUIRE(a[0]->kind == V_NAT || a[0]->kind == V_INT ||
            a[0]->kind == V_DEC || a[0]->kind == V_RAT,
            "VM trap: decimal formatting requires a numeric value");
    size_t places = 0, mode = 0;
    REQUIRE(a[1]->kind == V_NAT && pn_big_fits_size(&a[1]->as.integer, &places) && places <= 1000,
            "VM trap: decimal formatting precision must be 0 through 1000");
    REQUIRE(a[2]->kind == V_NAT && pn_big_fits_size(&a[2]->as.integer, &mode) && mode <= 4,
            "VM trap: invalid decimal rounding mode");
    PnBigInt q = {0}, r = {0}, n = {0}, twice = {0};
    char *digits = NULL;
    uint8_t *text = NULL;
    Value *result = NULL;
    bool negative = false, remainder = false;
    int half = -1;
    size_t zeros = 0;
    if (a[0]->kind == V_RAT) {
        const PnBigInt *num = &a[0]->as.rational.numerator;
        const PnBigInt *den = &a[0]->as.rational.denominator;
        REQUIRE(den->sign > 0, "VM trap: invalid rational denominator");
        negative = num->sign < 0;
        if (!pn_big_copy(&n, num)) goto done;
        if (n.sign) n.sign = 1;
        if (!pn_big_pow10(&n, places) || !pn_big_divmod(&q, &r, &n, den)) goto done;
        remainder = !pn_big_is_zero(&r);
        if (remainder) {
            if (!pn_big_copy(&twice, &r) || !pn_big_mul_small(&twice, 2)) goto done;
            half = pn_big_compare(&twice, den);
        }
    } else {
        const PnBigInt *coefficient = a[0]->kind == V_DEC ? &a[0]->as.decimal.coefficient : &a[0]->as.integer;
        negative = coefficient->sign < 0;
        if (!pn_big_copy(&n, coefficient)) goto done;
        if (n.sign) n.sign = 1;
        int64_t shift = (int64_t)places + (a[0]->kind == V_DEC ? (int64_t)a[0]->as.decimal.exponent : 0);
        if (shift >= 0 || pn_big_is_zero(&n)) {
            if (!pn_big_copy(&q, &n)) goto done;
            zeros = pn_big_is_zero(&q) ? 0 : (size_t)shift;
        } else {
            digits = pn_big_string(&n);
            if (!digits) goto done;
            size_t length = strlen(digits), removed = (size_t)(-shift);
            size_t kept = length > removed ? length - removed : 0;
            if (kept && !pn_big_from_digits(&q, digits, kept, 1)) goto done;
            for (size_t i = kept; i < length; i++) if (digits[i] != '0') remainder = true;
            if (removed <= length) {
                half = digits[kept] < '5' ? -1 : digits[kept] > '5' ? 1 : 0;
                if (!half) for (size_t i = kept + 1; i < length; i++) if (digits[i] != '0') half = 1;
            }
            free(digits);
            digits = NULL;
        }
    }
    bool odd = q.len && (q.limbs[0] % 2 != 0);
    bool up = remainder && ((mode == 0 && (half > 0 || (half == 0 && odd))) ||
        (mode == 1 && half >= 0) || (mode == 3 && negative) || (mode == 4 && !negative));
    if (up && !pn_big_add_small(&q, 1)) goto done;
    if (pn_big_is_zero(&q)) negative = false;
    digits = pn_big_string(&q);
    if (!digits) goto done;
    size_t length = strlen(digits);
    if (zeros > SIZE_MAX - length) goto done;
    size_t total = length + zeros;
    size_t integer = total > places ? total - places : 1;
    size_t suffix = places ? places + 1 : 0;
    size_t sign = negative ? 1 : 0;
    if (integer > SIZE_MAX - suffix - sign) goto done;
    size_t size = integer + suffix + sign;
    text = malloc(size);
    if (!text) goto done;
    memset(text, '0', size);
    if (negative) text[0] = '-';
    if (places) text[sign + integer] = '.';
    /* Copy significant digits into the already zero-filled fixed-point layout. */
    size_t leading = total <= places ? places + 1 - total : 0;
    for (size_t i = 0; i < length; i++) {
        size_t position = leading + i;
        text[sign + position + (places && position >= integer ? 1 : 0)] = (uint8_t)digits[i];
    }
    result = value_data(V_STR, text, size);
done:
    free(text);
    free(digits);
    pn_big_free(&q);
    pn_big_free(&r);
    pn_big_free(&n);
    pn_big_free(&twice);
    return result;
}

Value *builtins_numeric_call(VM *vm, const char *name, Value **a)
{
    if (!strcmp(name, "format_decimal_numeric")) return format_decimal_numeric(vm, a);

    if (!strcmp(name, "numeric_is_integral")) {
        REQUIRE(a[0]->kind == V_RAT, "VM trap: numeric_is_integral requires Rat");
        return value_bool(pn_big_is_one(&a[0]->as.rational.denominator));
    }

    if (!strcmp(name, "$unit")) {
        return value_unit();
    }

    if (!strcmp(name, "quotient")) {
        REQUIRE(a[0]->kind == V_NAT && a[1]->kind == V_NAT,
                "VM trap: quotient requires Nat operands");
        REQUIRE(!pn_big_is_zero(&a[1]->as.integer), "VM trap: division by zero");
        PnBigInt q = {0}, r = {0};
        if (!pn_big_divmod(&q, &r, &a[0]->as.integer, &a[1]->as.integer)) {
            return NULL;
        }
        Value *out = value_big(V_NAT, &q);
        pn_big_free(&q);
        pn_big_free(&r);
        return out;
    }

    if (!strcmp(name, "nat") || !strcmp(name, "dec")) {
        REQUIRE(a[0]->kind == V_RAT, "VM trap: rational conversion requires Rat");
        const PnBigInt *n = &a[0]->as.rational.numerator, *d = &a[0]->as.rational.denominator;
        if (!strcmp(name, "nat")) {
            REQUIRE(n->sign >= 0 && pn_big_is_one(d), "VM trap: Rat is not an exact Nat");
            return value_big(V_NAT, n);
        }
        Decimal numerator = {.coefficient = *n}, denominator = {.coefficient = *d};
        return decimal_binary_classified(3, &numerator, &denominator, &vm->error, &vm->fault_kind);
    }
    vm->error = "VM trap: unknown builtin";
    return NULL;
}
