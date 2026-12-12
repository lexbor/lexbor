/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#ifndef TEST_LEXBOR_CORE_DTOA_ORACLE_H
#define TEST_LEXBOR_CORE_DTOA_ORACLE_H

#include <math.h>

#include <lexbor/core/base.h>


#define TEST_DTOA_ORACLE_LIMBS 48

#define TEST_DTOA_ORACLE_DIGITS 40

#define TEST_DTOA_ORACLE_HIDDEN   0x0010000000000000ULL
#define TEST_DTOA_ORACLE_MASK     0x000FFFFFFFFFFFFFULL
#define TEST_DTOA_ORACLE_EXP_MIN  (-1074)


typedef struct {
    uint32_t limbs[TEST_DTOA_ORACLE_LIMBS];
    size_t   length;
}
test_dtoa_oracle_big_t;


static void
test_dtoa_oracle_big_set(test_dtoa_oracle_big_t *big, uint64_t value)
{
    big->limbs[0] = (uint32_t) value;
    big->limbs[1] = (uint32_t) (value >> 32);
    big->length = (big->limbs[1] != 0) ? 2 : (big->limbs[0] != 0);
}

static void
test_dtoa_oracle_big_mul(test_dtoa_oracle_big_t *big, uint32_t mul)
{
    size_t i;
    uint64_t carry;

    carry = 0;

    for (i = 0; i < big->length; i++) {
        carry += (uint64_t) big->limbs[i] * mul;
        big->limbs[i] = (uint32_t) carry;
        carry >>= 32;
    }

    if (carry != 0 && big->length < TEST_DTOA_ORACLE_LIMBS) {
        big->limbs[big->length++] = (uint32_t) carry;
    }
}

static void
test_dtoa_oracle_big_pow10(test_dtoa_oracle_big_t *big, unsigned exp)
{
    static const uint32_t pow10[10] = {
        1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000,
        1000000000
    };

    while (exp >= 9) {
        test_dtoa_oracle_big_mul(big, pow10[9]);
        exp -= 9;
    }

    if (exp != 0) {
        test_dtoa_oracle_big_mul(big, pow10[exp]);
    }
}

static void
test_dtoa_oracle_big_shift(test_dtoa_oracle_big_t *big, unsigned shift)
{
    size_t i, words, length;
    unsigned bits;
    uint64_t hi, lo;

    if (big->length == 0) {
        return;
    }

    words = shift / 32;
    bits = shift % 32;

    length = big->length + words + 1;

    if (length > TEST_DTOA_ORACLE_LIMBS) {
        length = TEST_DTOA_ORACLE_LIMBS;
    }

    for (i = length; i > words; i--) {
        hi = (i - 1 - words < big->length) ? big->limbs[i - 1 - words] : 0;
        lo = (i >= words + 2) ? big->limbs[i - 2 - words] : 0;

        big->limbs[i - 1] = (uint32_t) ((((hi << 32) | lo) << bits) >> 32);
    }

    for (i = 0; i < words; i++) {
        big->limbs[i] = 0;
    }

    big->length = length;

    while (big->length != 0 && big->limbs[big->length - 1] == 0) {
        big->length--;
    }
}

static int
test_dtoa_oracle_big_compare(const test_dtoa_oracle_big_t *a,
                             const test_dtoa_oracle_big_t *b)
{
    size_t i;

    if (a->length != b->length) {
        return (a->length < b->length) ? -1 : 1;
    }

    for (i = a->length; i > 0; i--) {
        if (a->limbs[i - 1] != b->limbs[i - 1]) {
            return (a->limbs[i - 1] < b->limbs[i - 1]) ? -1 : 1;
        }
    }

    return 0;
}

static void
test_dtoa_oracle_big_add(test_dtoa_oracle_big_t *out,
                         const test_dtoa_oracle_big_t *a,
                         const test_dtoa_oracle_big_t *b)
{
    size_t i, length;
    uint64_t carry;

    length = (a->length > b->length) ? a->length : b->length;
    carry = 0;

    for (i = 0; i < length; i++) {
        carry += (uint64_t) ((i < a->length) ? a->limbs[i] : 0)
                 + ((i < b->length) ? b->limbs[i] : 0);
        out->limbs[i] = (uint32_t) carry;
        carry >>= 32;
    }

    if (carry != 0 && length < TEST_DTOA_ORACLE_LIMBS) {
        out->limbs[length++] = (uint32_t) carry;
    }

    out->length = length;
}

static void
test_dtoa_oracle_big_sub(test_dtoa_oracle_big_t *a,
                         const test_dtoa_oracle_big_t *b)
{
    size_t i;
    int64_t borrow;

    borrow = 0;

    for (i = 0; i < a->length; i++) {
        borrow += (int64_t) a->limbs[i]
                  - (int64_t) ((i < b->length) ? b->limbs[i] : 0);
        a->limbs[i] = (uint32_t) borrow;
        borrow = (borrow < 0) ? -1 : 0;
    }

    while (a->length != 0 && a->limbs[a->length - 1] == 0) {
        a->length--;
    }
}

static int
test_dtoa_oracle_big_compare_sum(const test_dtoa_oracle_big_t *a,
                                 const test_dtoa_oracle_big_t *b,
                                 const test_dtoa_oracle_big_t *c)
{
    test_dtoa_oracle_big_t sum;

    test_dtoa_oracle_big_add(&sum, a, b);

    return test_dtoa_oracle_big_compare(&sum, c);
}

static size_t
test_dtoa_oracle(double num, lxb_char_t *digits, int *n)
{
    int e, k, cmp;
    bool even, tc_low, tc_high;
    size_t count, i;
    uint32_t d;
    uint64_t bits, f;
    test_dtoa_oracle_big_t r, s, mp, mm, tmp;

    if (!(num > 0.0) || isinf(num)) {
        *n = 0;
        return 0;
    }

    memcpy(&bits, &num, sizeof(double));

    if ((bits >> 52) == 0) {
        f = bits & TEST_DTOA_ORACLE_MASK;
        e = TEST_DTOA_ORACLE_EXP_MIN;
    }
    else {
        f = (bits & TEST_DTOA_ORACLE_MASK) | TEST_DTOA_ORACLE_HIDDEN;
        e = (int) (bits >> 52) - 1075;
    }

    even = (f & 1) == 0;

    test_dtoa_oracle_big_set(&r, f);

    if (e >= 0) {
        test_dtoa_oracle_big_set(&mp, 1);
        test_dtoa_oracle_big_shift(&mp, (unsigned) e);
        mm = mp;

        if (f != TEST_DTOA_ORACLE_HIDDEN) {
            test_dtoa_oracle_big_shift(&r, (unsigned) e + 1);
            test_dtoa_oracle_big_set(&s, 2);
        }
        else {
            test_dtoa_oracle_big_shift(&r, (unsigned) e + 2);
            test_dtoa_oracle_big_set(&s, 4);
            test_dtoa_oracle_big_shift(&mp, 1);
        }
    }
    else {
        test_dtoa_oracle_big_set(&s, 1);

        if (e == TEST_DTOA_ORACLE_EXP_MIN || f != TEST_DTOA_ORACLE_HIDDEN) {
            test_dtoa_oracle_big_shift(&r, 1);
            test_dtoa_oracle_big_shift(&s, (unsigned) (1 - e));
            test_dtoa_oracle_big_set(&mp, 1);
            test_dtoa_oracle_big_set(&mm, 1);
        }
        else {
            test_dtoa_oracle_big_shift(&r, 2);
            test_dtoa_oracle_big_shift(&s, (unsigned) (2 - e));
            test_dtoa_oracle_big_set(&mp, 2);
            test_dtoa_oracle_big_set(&mm, 1);
        }
    }

    k = (int) ceil(log10(num));

    if (k >= 0) {
        test_dtoa_oracle_big_pow10(&s, (unsigned) k);
    }
    else {
        test_dtoa_oracle_big_pow10(&r, (unsigned) -k);
        test_dtoa_oracle_big_pow10(&mp, (unsigned) -k);
        test_dtoa_oracle_big_pow10(&mm, (unsigned) -k);
    }

    for (;;) {
        cmp = test_dtoa_oracle_big_compare_sum(&r, &mp, &s);

        if (even ? cmp < 0 : cmp <= 0) {
            break;
        }

        test_dtoa_oracle_big_mul(&s, 10);
        k++;
    }

    for (;;) {
        tmp = r;
        test_dtoa_oracle_big_add(&tmp, &tmp, &mp);
        test_dtoa_oracle_big_mul(&tmp, 10);

        cmp = test_dtoa_oracle_big_compare(&tmp, &s);

        if (even ? cmp >= 0 : cmp > 0) {
            break;
        }

        test_dtoa_oracle_big_mul(&r, 10);
        test_dtoa_oracle_big_mul(&mp, 10);
        test_dtoa_oracle_big_mul(&mm, 10);
        k--;
    }

    count = 0;

    for (;;) {
        test_dtoa_oracle_big_mul(&r, 10);
        test_dtoa_oracle_big_mul(&mp, 10);
        test_dtoa_oracle_big_mul(&mm, 10);

        d = 0;

        while (test_dtoa_oracle_big_compare(&r, &s) >= 0) {
            test_dtoa_oracle_big_sub(&r, &s);
            d++;
        }

        cmp = test_dtoa_oracle_big_compare(&r, &mm);
        tc_low = even ? cmp <= 0 : cmp < 0;

        cmp = test_dtoa_oracle_big_compare_sum(&r, &mp, &s);
        tc_high = even ? cmp >= 0 : cmp > 0;

        if (!tc_low && !tc_high && count + 1 < TEST_DTOA_ORACLE_DIGITS) {
            digits[count++] = (lxb_char_t) ('0' + d);
            continue;
        }

        if (tc_low && tc_high) {
            tmp = r;
            test_dtoa_oracle_big_shift(&tmp, 1);
            cmp = test_dtoa_oracle_big_compare(&tmp, &s);

            if (cmp > 0 || (cmp == 0 && (d & 1) != 0)) {
                d++;
            }
        }
        else if (tc_high) {
            d++;
        }

        digits[count++] = (lxb_char_t) ('0' + d);
        break;
    }

    for (i = count; i > 0 && digits[i - 1] > '9'; i--) {
        digits[i - 1] = '0';

        if (i > 1) {
            digits[i - 2]++;
        }
        else {
            digits[0] = '1';
            k++;
        }
    }

    while (count > 1 && digits[count - 1] == '0') {
        count--;
    }

    *n = k;

    return count;
}


#endif /* TEST_LEXBOR_CORE_DTOA_ORACLE_H */
