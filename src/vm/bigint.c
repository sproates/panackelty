#include "bigint.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE UINT32_C(1000000000)

static void normalize(PnBigInt *value)
{
    while (value->len && value->limbs[value->len - 1] == 0) {
        value->len--;
    }
    if (!value->len) {
        value->sign = 0;
    }
}

static bool resize(PnBigInt *value, size_t length)
{
    if (length > SIZE_MAX / sizeof(uint32_t)) {
        return false;
    }
    uint32_t *next = length ? realloc(value->limbs, length * sizeof(uint32_t)) : NULL;
    if (length && !next) {
        return false;
    }
    if (length > value->len) {
        memset(next + value->len, 0, (length - value->len) * sizeof(uint32_t));
    }
    value->limbs = next;
    value->len = length;
    return true;
}

void pn_big_init(PnBigInt *value)
{
    value->sign = 0;
    value->len = 0;
    value->limbs = NULL;
}

void pn_big_free(PnBigInt *value)
{
    free(value->limbs);
    pn_big_init(value);
}

bool pn_big_copy(PnBigInt *out, const PnBigInt *value)
{
    pn_big_init(out);
    if (!resize(out, value->len)) {
        return false;
    }
    if (value->len) {
        memcpy(out->limbs, value->limbs, value->len * sizeof(uint32_t));
    }
    out->sign = value->sign;
    return true;
}

bool pn_big_from_u64(PnBigInt *out, uint64_t value)
{
    pn_big_init(out);
    if (!value) {
        return true;
    }
    size_t count = 0;
    for (uint64_t rest = value; rest; rest /= BASE) {
        count++;
    }
    if (!resize(out, count)) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        out->limbs[i] = (uint32_t)(value % BASE);
        value /= BASE;
    }
    out->sign = 1;
    return true;
}

bool pn_big_mul_small(PnBigInt *value, uint32_t factor)
{
    if (!value->sign || factor == 1) {
        return true;
    }
    if (!factor) {
        value->len = 0;
        value->sign = 0;
        return true;
    }
    uint64_t carry = 0;
    for (size_t i = 0; i < value->len; i++) {
        uint64_t product = (uint64_t)value->limbs[i] * factor + carry;
        value->limbs[i] = (uint32_t)(product % BASE);
        carry = product / BASE;
    }
    if (carry) {
        size_t old = value->len;
        if (!resize(value, old + 1)) {
            return false;
        }
        value->limbs[old] = (uint32_t)carry;
    }
    return true;
}

bool pn_big_add_small(PnBigInt *value, uint32_t addend)
{
    if (!addend) {
        return true;
    }
    if (!value->sign) {
        pn_big_free(value);
        return pn_big_from_u64(value, addend);
    }
    uint64_t carry = addend;
    size_t i = 0;
    while (carry && i < value->len) {
        uint64_t sum = value->limbs[i] + carry;
        value->limbs[i++] = (uint32_t)(sum % BASE);
        carry = sum / BASE;
    }
    if (carry) {
        size_t old = value->len;
        if (!resize(value, old + 1)) {
            return false;
        }
        value->limbs[old] = (uint32_t)carry;
    }
    return true;
}

bool pn_big_from_bytes(PnBigInt *out, const uint8_t *bytes, size_t length)
{
    pn_big_init(out);
    for (size_t i = 0; i < length; i++) {
        if (!pn_big_mul_small(out, 256) || !pn_big_add_small(out, bytes[i])) {
            pn_big_free(out);
            return false;
        }
    }
    return true;
}

bool pn_big_from_digits(PnBigInt *out, const char *digits, size_t length, int sign)
{
    pn_big_init(out);
    for (size_t i = 0; i < length; i++) {
        if (digits[i] < '0' || digits[i] > '9' || !pn_big_mul_small(out, 10) ||
            !pn_big_add_small(out, (uint32_t)(digits[i] - '0'))) {
            pn_big_free(out);
            return false;
        }
    }
    if (out->len) {
        out->sign = sign < 0 ? -1 : 1;
    }
    return true;
}

char *pn_big_string(const PnBigInt *value)
{
    if (!value->sign) {
        char *z = malloc(2);
        if (z) {
            memcpy(z, "0", 2);
        }
        return z;
    }
    size_t cap = value->len * 9 + 2;
    char *text = malloc(cap);
    if (!text) {
        return NULL;
    }
    size_t at = 0;
    if (value->sign < 0) {
        text[at++] = '-';
    }
    at += (size_t)snprintf(text + at, cap - at, "%u", value->limbs[value->len - 1]);
    for (size_t i = value->len - 1; i-- > 0;) {
        at += (size_t)snprintf(text + at, cap - at, "%09u", value->limbs[i]);
    }
    return text;
}

static int abs_compare(const PnBigInt *a, const PnBigInt *b)
{
    if (a->len != b->len) {
        return a->len < b->len ? -1 : 1;
    }
    for (size_t i = a->len; i-- > 0;) {
        if (a->limbs[i] != b->limbs[i]) {
            return a->limbs[i] < b->limbs[i] ? -1 : 1;
        }
    }
    return 0;
}

int pn_big_compare(const PnBigInt *a, const PnBigInt *b)
{
    if (a->sign != b->sign) {
        return a->sign < b->sign ? -1 : 1;
    }
    int result = abs_compare(a, b);
    return a->sign < 0 ? -result : result;
}

static bool abs_add(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    size_t count = (a->len > b->len ? a->len : b->len) + 1;
    pn_big_init(out);
    if (!resize(out, count)) {
        return false;
    }
    uint64_t carry = 0;
    for (size_t i = 0; i + 1 < count; i++) {
        uint64_t sum = carry + (i < a->len ? a->limbs[i] : 0) + (i < b->len ? b->limbs[i] : 0);
        out->limbs[i] = (uint32_t)(sum % BASE);
        carry = sum / BASE;
    }
    out->limbs[count - 1] = (uint32_t)carry;
    normalize(out);
    return true;
}

static bool abs_sub(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    pn_big_init(out);
    if (!resize(out, a->len)) {
        return false;
    }
    int64_t borrow = 0;
    for (size_t i = 0; i < a->len; i++) {
        int64_t diff = (int64_t)a->limbs[i] - (i < b->len ? b->limbs[i] : 0) - borrow;
        if (diff < 0) {
            diff += BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }
        out->limbs[i] = (uint32_t)diff;
    }
    normalize(out);
    return true;
}

bool pn_big_add(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    if (!a->sign) {
        return pn_big_copy(out, b);
    }
    if (!b->sign) {
        return pn_big_copy(out, a);
    }
    bool ok;
    if (a->sign == b->sign) {
        ok = abs_add(out, a, b);
        if (ok) {
            out->sign = a->sign;
        }
        return ok;
    }
    int cmp = abs_compare(a, b);
    if (!cmp) {
        pn_big_init(out);
        return true;
    }
    ok = cmp > 0 ? abs_sub(out, a, b) : abs_sub(out, b, a);
    if (ok) {
        out->sign = cmp > 0 ? a->sign : b->sign;
    }
    return ok;
}

bool pn_big_sub(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    PnBigInt neg = *b;
    neg.sign = -neg.sign;
    return pn_big_add(out, a, &neg);
}

bool pn_big_mul(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    pn_big_init(out);
    if (!a->sign || !b->sign) {
        return true;
    }
    if (a->len > SIZE_MAX - b->len || !resize(out, a->len + b->len)) {
        return false;
    }
    for (size_t i = 0; i < a->len; i++) {
        uint64_t carry = 0;
        for (size_t j = 0; j < b->len; j++) {
            uint64_t current = out->limbs[i + j] + (uint64_t)a->limbs[i] * b->limbs[j] + carry;
            out->limbs[i + j] = (uint32_t)(current % BASE);
            carry = current / BASE;
        }
        size_t k = i + b->len;
        while (carry) {
            uint64_t current = out->limbs[k] + carry;
            out->limbs[k++] = (uint32_t)(current % BASE);
            carry = current / BASE;
        }
    }
    out->sign = a->sign * b->sign;
    normalize(out);
    return true;
}

/* Fixed-storage products for bounded comparisons. Each row's final carry goes
 * into a fresh highest limb; no unbounded carry-propagation loop is needed. */
static PnBigInt product_into(const PnBigInt *a, const PnBigInt *b, uint32_t *limbs)
{
    PnBigInt product = {a->sign * b->sign, a->len + b->len, limbs};
    memset(limbs, 0, product.len * sizeof(*limbs));
    for (size_t i = 0; i < a->len; i++) {
        uint64_t carry = 0;
        for (size_t j = 0; j < b->len; j++) {
            uint64_t current = limbs[i + j] + (uint64_t)a->limbs[i] * b->limbs[j] + carry;
            limbs[i + j] = (uint32_t)(current % BASE); carry = current / BASE;
        }
        limbs[i + b->len] = (uint32_t)carry;
    }
    normalize(&product);
    return product;
}

static bool product_work(size_t a, size_t b, size_t capacity, size_t *remaining)
{
    if (!a || !b || b > capacity || a > capacity - b || a > *remaining / b) return false;
    *remaining -= a * b;
    if (a > *remaining) return false;
    *remaining -= a; /* Per-row carry stores. */
    size_t length = a + b;
    if (length > *remaining / 3) return false;
    *remaining -= length * 3; /* Clear, normalise and final comparison. */
    return true;
}

bool pn_big_compare_products(const PnBigInt *a, const PnBigInt *b,
    const PnBigInt *c, const PnBigInt *d, uint32_t *left, uint32_t *right,
    size_t capacity, size_t *work, size_t limit, int *order)
{
    if (!work || !order || *work >= limit || capacity > SIZE_MAX / sizeof(uint32_t)) return false;
    size_t remaining = limit - *work - 1;
    int left_sign = a->sign * b->sign, right_sign = c->sign * d->sign;
    if (left_sign != right_sign || !left_sign) {
        (*work)++; *order = (left_sign > right_sign) - (left_sign < right_sign); return true;
    }
    if (!product_work(a->len, b->len, capacity, &remaining) ||
        !product_work(c->len, d->len, capacity, &remaining)) return false;
    *work = limit - remaining;
    PnBigInt lhs = product_into(a, b, left), rhs = product_into(c, d, right);
    *order = pn_big_compare(&lhs, &rhs);
    return true;
}

static void fixed_abs_sub(PnBigInt *out, const PnBigInt *a, const PnBigInt *b)
{
    int64_t borrow = 0;
    for (size_t i = 0; i < a->len; i++) {
        int64_t digit = (int64_t)a->limbs[i] - (i < b->len ? b->limbs[i] : 0) - borrow;
        borrow = digit < 0;
        out->limbs[i] = (uint32_t)(digit + (borrow ? BASE : 0));
    }
    out->len = a->len; out->sign = 1; normalize(out);
}

static PnBigInt fixed_small_product(const PnBigInt *a, uint32_t factor, uint32_t *storage)
{
    PnBigInt out = {1, a->len + 1, storage}; uint64_t carry = 0;
    for (size_t i = 0; i < a->len; i++) {
        uint64_t digit = (uint64_t)a->limbs[i] * factor + carry;
        storage[i] = (uint32_t)(digit % BASE); carry = digit / BASE;
    }
    storage[a->len] = (uint32_t)carry; normalize(&out); return out;
}

/* No allocations or growth: capacities and conservative loop work are checked
 * before touching operands' limbs or either caller-owned output buffer. */
bool pn_big_fixed_binary(unsigned op, const PnBigInt *a, const PnBigInt *b,
    PnBigInt *out, uint32_t *storage, size_t capacity, uint32_t *scratch,
    size_t scratch_capacity, size_t *work, size_t limit)
{
    if (!work || *work >= limit || op > PN_FIXED_MOD) return false;
    size_t remaining = limit - *work - 1;
    size_t maximum = a->len > b->len ? a->len : b->len;
    if (op == PN_FIXED_MUL) {
        if (!a->sign || !b->sign) { (*work)++; *out = (PnBigInt){0}; return true; }
        if (!product_work(a->len, b->len, capacity, &remaining)) return false;
        *work = limit - remaining; *out = product_into(a, b, storage); return true;
    }
    if (op == PN_FIXED_MOD) {
        if (b->sign <= 0 || !b->len || b->len >= capacity) return false;
        if (b->len == 1) {
            if (remaining < 4 || a->len > (remaining - 4) / 2) return false;
            *work += 1 + a->len * 2 + 4;
            uint64_t remainder = 0;
            for (size_t i = a->len; i-- > 0;) remainder = (remainder * BASE + a->limbs[i]) % b->limbs[0];
            if (remainder && a->sign < 0) remainder = b->limbs[0] - remainder;
            storage[0] = (uint32_t)remainder;
            *out = (PnBigInt){remainder ? 1 : 0, remainder ? 1u : 0u, storage}; return true;
        }
        size_t width = b->len + 1;
        if (width > scratch_capacity / 2 || width > remaining / 128) return false;
        size_t per_digit = width * 128;
        if (remaining < width || a->len > (remaining - width) / per_digit) return false;
        *work += 1 + a->len * per_digit + width;
        PnBigInt remainder = {0, 0, scratch}; uint32_t *probe_storage = scratch + width;
        for (size_t pos = a->len; pos-- > 0;) {
            memmove(remainder.limbs + 1, remainder.limbs, remainder.len * sizeof(uint32_t));
            remainder.limbs[0] = a->limbs[pos]; remainder.len++; remainder.sign = 1; normalize(&remainder);
            uint32_t lo = 0, hi = BASE - 1, best = 0;
            while (lo <= hi) {
                uint32_t mid = lo + (hi - lo) / 2;
                PnBigInt probe = fixed_small_product(b, mid, probe_storage);
                int order = abs_compare(&probe, &remainder);
                if (order <= 0) { best = mid; if (mid == BASE - 1) break; lo = mid + 1; }
                else { if (!mid) break; hi = mid - 1; }
            }
            if (best) {
                PnBigInt product = fixed_small_product(b, best, probe_storage);
                fixed_abs_sub(&remainder, &remainder, &product);
            }
        }
        *out = (PnBigInt){remainder.sign, remainder.len, storage};
        if (a->sign < 0 && remainder.sign) fixed_abs_sub(out, b, &remainder);
        else if (remainder.len) memcpy(storage, remainder.limbs, remainder.len * sizeof(uint32_t));
        return true;
    }
    if (maximum >= capacity || remaining < 3 || maximum > (remaining - 3) / 4) return false;
    *work += 1 + maximum * 4 + 3;
    int sign = op == PN_FIXED_SUB ? -b->sign : b->sign;
    *out = (PnBigInt){a->sign, maximum + 1, storage};
    if (a->sign == sign) {
        uint64_t carry = 0;
        for (size_t i = 0; i < maximum; i++) {
            uint64_t digit = carry + (i < a->len ? a->limbs[i] : 0) + (i < b->len ? b->limbs[i] : 0);
            storage[i] = (uint32_t)(digit % BASE); carry = digit / BASE;
        }
        storage[maximum] = (uint32_t)carry; normalize(out);
    } else {
        int order = abs_compare(a, b);
        if (order >= 0) { fixed_abs_sub(out, a, b); if (out->len) out->sign = a->sign; }
        else { fixed_abs_sub(out, b, a); if (out->len) out->sign = sign; }
    }
    return true;
}

uint32_t pn_big_div_small(PnBigInt *value, uint32_t divisor)
{
    uint64_t remainder = 0;
    for (size_t i = value->len; i-- > 0;) {
        uint64_t current = remainder * BASE + value->limbs[i];
        value->limbs[i] = (uint32_t)(current / divisor);
        remainder = current % divisor;
    }
    normalize(value);
    return (uint32_t)remainder;
}

static bool shift_base_add(PnBigInt *value, uint32_t limb)
{
    if (!value->len && !limb) {
        return true;
    }
    size_t old = value->len;
    if (!resize(value, old + 1)) {
        return false;
    }
    memmove(value->limbs + 1, value->limbs, old * sizeof(uint32_t));
    value->limbs[0] = limb;
    value->sign = 1;
    return true;
}

bool pn_big_divmod(PnBigInt *q, PnBigInt *r, const PnBigInt *a, const PnBigInt *b)
{
    pn_big_init(q);
    pn_big_init(r);
    if (!b->sign) {
        return false;
    }
    PnBigInt aa = {0}, bb = {0};
    if (!pn_big_copy(&aa, a) || !pn_big_copy(&bb, b)) {
        goto fail;
    }
    aa.sign = aa.len ? 1 : 0;
    bb.sign = bb.len ? 1 : 0;
    if (abs_compare(&aa, &bb) < 0) {
        pn_big_free(&aa);
        pn_big_free(&bb);
        return pn_big_copy(r, a);
    }
    if (!resize(q, aa.len)) {
        pn_big_free(&aa);
        pn_big_free(&bb);
        return false;
    }
    for (size_t pos = aa.len; pos-- > 0;) {
        if (!shift_base_add(r, aa.limbs[pos])) {
            goto fail;
        }
        uint32_t lo = 0, hi = BASE - 1, best = 0;
        while (lo <= hi) {
            uint32_t mid = lo + (hi - lo) / 2;
            PnBigInt probe = {0};
            if (!pn_big_copy(&probe, &bb) || !pn_big_mul_small(&probe, mid)) {
                pn_big_free(&probe);
                goto fail;
            }
            int cmp = abs_compare(&probe, r);
            pn_big_free(&probe);
            if (cmp <= 0) {
                best = mid;
                if (mid == BASE - 1) {
                    break;
                }
                lo = mid + 1;
            } else {
                if (!mid) {
                    break;
                }
                hi = mid - 1;
            }
        }
        q->limbs[pos] = best;
        if (best) {
            PnBigInt product = {0}, next = {0};
            if (!pn_big_copy(&product, &bb) || !pn_big_mul_small(&product, best) ||
                !abs_sub(&next, r, &product)) {
                pn_big_free(&product);
                pn_big_free(&next);
                goto fail;
            }
            pn_big_free(&product);
            pn_big_free(r);
            *r = next;
        }
    }
    q->sign = q->len ? a->sign * b->sign : 0;
    normalize(q);
    r->sign = r->len ? a->sign : 0;
    pn_big_free(&aa);
    pn_big_free(&bb);
    return true;
fail:
    pn_big_free(&aa);
    pn_big_free(&bb);
    pn_big_free(q);
    pn_big_free(r);
    return false;
}

bool pn_big_pow10(PnBigInt *value, size_t power)
{
    while (power--) {
        if (!pn_big_mul_small(value, 10)) {
            return false;
        }
    }
    return true;
}

bool pn_big_is_zero(const PnBigInt *value)
{
    return value->sign == 0;
}

bool pn_big_is_one(const PnBigInt *value)
{
    return value->sign == 1 && value->len == 1 && value->limbs[0] == 1;
}

bool pn_big_fits_size(const PnBigInt *value, size_t *out)
{
    if (value->sign < 0) {
        return false;
    }
    size_t result = 0;
    for (size_t i = value->len; i-- > 0;) {
        if (result > (SIZE_MAX - value->limbs[i]) / BASE) {
            return false;
        }
        result = result * BASE + value->limbs[i];
    }
    *out = result;
    return true;
}
