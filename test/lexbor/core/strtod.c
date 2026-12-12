/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <float.h>
#include <math.h>

#include <unit/test.h>

#include <lexbor/core/strtod.h>


static double
strtod_lexbor(const char *digits, int exp)
{
    return lexbor_strtod_internal((const lxb_char_t *) digits,
                                  strlen(digits), exp);
}

static double
strtod_libc(const char *digits, int exp)
{
    char buf[192];

    (void) snprintf(buf, sizeof(buf), "%se%d", digits, exp);

    return strtod(buf, NULL);
}

static bool
strtod_ok(const char *digits, int exp)
{
    return strtod_lexbor(digits, exp) == strtod_libc(digits, exp);
}

static unsigned long strtod_seed = 1;

static unsigned
strtod_random(unsigned max)
{
    strtod_seed = strtod_seed * 1103515245UL + 12345UL;

    return (unsigned) ((strtod_seed >> 16) & 0x7FFF) % max;
}

static void
strtod_digits(char *buf, size_t count)
{
    size_t i;

    for (i = 0; i < count; i++) {
        buf[i] = (char) ('0' + strtod_random(10));
    }

    if (count != 0) {
        if (buf[0] == '0') {
            buf[0] = '1';
        }

        if (buf[count - 1] == '0') {
            buf[count - 1] = '9';
        }
    }

    buf[count] = '\0';
}

#define STRTOD_DEC_LIMBS 160
#define STRTOD_DEC_BASE  1000000000U

static int
strtod_decimal(uint64_t m, int e, char *out, size_t *length)
{
    int exp10, times;
    size_t count, i, n;
    uint32_t mul, limbs[STRTOD_DEC_LIMBS];
    uint64_t v, carry;
    char buf[16];

    count = 0;

    while (m != 0) {
        limbs[count++] = (uint32_t) (m % STRTOD_DEC_BASE);
        m /= STRTOD_DEC_BASE;
    }

    if (e >= 0) {
        times = e;
        exp10 = 0;
    }
    else {
        times = -e;
        exp10 = e;
    }

    while (times > 0) {
        if (e >= 0) {
            n = (times >= 28) ? 28 : (size_t) times;
            mul = (uint32_t) 1 << n;
        }
        else {
            n = (times >= 12) ? 12 : (size_t) times;
            mul = 1;

            for (i = 0; i < n; i++) {
                mul *= 5;
            }
        }

        times -= (int) n;
        carry = 0;

        for (i = 0; i < count; i++) {
            v = (uint64_t) limbs[i] * mul + carry;
            limbs[i] = (uint32_t) (v % STRTOD_DEC_BASE);
            carry = v / STRTOD_DEC_BASE;
        }

        while (carry != 0) {
            limbs[count++] = (uint32_t) (carry % STRTOD_DEC_BASE);
            carry /= STRTOD_DEC_BASE;
        }
    }

    n = 0;

    if (count == 0) {
        out[n++] = '0';
    }
    else {
        n = (size_t) snprintf(out, 16, "%u", (unsigned) limbs[count - 1]);

        for (i = count - 1; i > 0; i--) {
            (void) snprintf(buf, sizeof(buf), "%09u",
                            (unsigned) limbs[i - 1]);
            memcpy(&out[n], buf, 9);
            n += 9;
        }
    }

    out[n] = '\0';
    *length = n;

    return exp10;
}

static void
strtod_decrement(char *digits, size_t length)
{
    while (length != 0) {
        length--;

        if (digits[length] != '0') {
            digits[length]--;
            return;
        }

        digits[length] = '9';
    }
}

TEST_BEGIN(simple)
{
    test_eq_double(strtod_lexbor("0", 0), 0.0);
    test_eq_double(strtod_lexbor("000", 5), 0.0);
    test_eq_double(strtod_lexbor("1", 0), 1.0);
    test_eq_double(strtod_lexbor("15", -1), 1.5);
    test_eq_double(strtod_lexbor("1", -1), 0.1);
    test_eq_double(strtod_lexbor("3", -1), 0.3);
    test_eq_double(strtod_lexbor("12345", -2), 123.45);
    test_eq_double(strtod_lexbor("100", 0), 100.0);
    test_eq_double(strtod_lexbor("00100", -2), 1.0);
    test_eq_double(strtod_lexbor("2500", -3), 2.5);
    test_eq_double(strtod_lexbor("1", 22), 1e22);
    test_eq_double(strtod_lexbor("1", -22), 1e-22);
    test_eq_double(strtod_lexbor("999999999999999", 0), 999999999999999.0);
    test_eq_double(strtod_lexbor("999999999999999", 22), 999999999999999e22);
    test_eq_double(strtod_lexbor("999999999999999", -22),
                   999999999999999e-22);
}
TEST_END

TEST_BEGIN(exact)
{
    int exp;
    size_t i, count;
    char buf[32];

    for (count = 1; count <= 15; count++) {
        for (exp = -22; exp <= 22; exp++) {
            for (i = 0; i < 40; i++) {
                strtod_digits(buf, count);

                if (!strtod_ok(buf, exp)) {
                    TEST_PRINTLN("%se%d", buf, exp);
                    test_eq_bool(false, true);
                }
            }
        }
    }

    for (exp = -30; exp <= 22; exp++) {
        strtod_digits(buf, 12);
        memcpy(&buf[12], "0000000", 8);

        if (!strtod_ok(buf, exp)) {
            TEST_PRINTLN("%se%d", buf, exp);
            test_eq_bool(false, true);
        }
    }
}
TEST_END

TEST_BEGIN(beyond)
{
    int exp;
    size_t i, count;
    char buf[48];

    for (count = 1; count <= 40; count++) {
        for (exp = -60; exp <= 60; exp += 3) {
            for (i = 0; i < 5; i++) {
                strtod_digits(buf, count);

                if (!strtod_ok(buf, exp)) {
                    TEST_PRINTLN("%se%d", buf, exp);
                    test_eq_bool(false, true);
                }
            }
        }
    }

    test_eq_bool(isinf(strtod_lexbor("1", 309)) != 0, true);
    test_eq_double(strtod_lexbor("1", -325), 0.0);
}
TEST_END

TEST_BEGIN(exponent_limits)
{
    int exp;
    size_t i, count;
    char buf[160];

    test_eq_bool(isinf(strtod_lexbor("1", INT_MAX)) != 0, true);
    test_eq_bool(isinf(strtod_lexbor("10", INT_MAX)) != 0, true);
    test_eq_bool(isinf(strtod_lexbor("100", INT_MAX - 1)) != 0, true);
    test_eq_bool(isinf(strtod_lexbor("123456789012345678901234567890",
                                     INT_MAX - 20)) != 0, true);
    test_eq_bool(isinf(strtod_lexbor("1", 309)) != 0, true);
    test_eq_double(strtod_lexbor("1", 308), 1e308);

    test_eq_double(strtod_lexbor("1", INT_MIN), 0.0);
    test_eq_double(strtod_lexbor("10", INT_MIN), 0.0);
    test_eq_double(strtod_lexbor("123456789012345678901234567890", INT_MIN),
                   0.0);
    test_eq_double(strtod_lexbor("1", -324), 0.0);
    test_eq_double(strtod_lexbor("5", -324), 5e-324);

    test_eq_double(strtod_lexbor("0000", INT_MAX), 0.0);
    test_eq_double(strtod_lexbor("0000", INT_MIN), 0.0);
    test_eq_double(lexbor_strtod_internal((const lxb_char_t *) "1", 0,
                                          INT_MAX), 0.0);

    for (count = 41; count <= 150; count += 7) {
        for (exp = -200; exp <= 150; exp += 25) {
            for (i = 0; i < 3; i++) {
                strtod_digits(buf, count);

                if (!strtod_ok(buf, exp)) {
                    TEST_PRINTLN("%se%d", buf, exp);
                    test_eq_bool(false, true);
                }
            }
        }
    }
}
TEST_END

TEST_BEGIN(halfway)
{
    int exp10, e2;
    size_t i, length;
    uint64_t bits, m;
    double d, next, even;
    char buf[1200 + 1100];

    for (i = 0; i < 20000; i++) {
        if (i == 0) {
            bits = 0;
        }
        else if (i == 1) {
            bits = 0x7FEFFFFFFFFFFFFFULL;
        }
        else if (i < 64) {
            bits = (uint64_t) i;
        }
        else {
            bits = ((uint64_t) strtod_random(0x8000) << 48)
                   ^ ((uint64_t) strtod_random(0x8000) << 33)
                   ^ ((uint64_t) strtod_random(0x8000) << 18)
                   ^ ((uint64_t) strtod_random(0x8000) << 3)
                   ^ (uint64_t) strtod_random(8);
            bits &= 0x7FFFFFFFFFFFFFFFULL;

            if ((bits >> 52) == 0x7FF) {
                bits &= 0x7FEFFFFFFFFFFFFFULL;
            }
        }

        memcpy(&d, &bits, sizeof(double));
        next = nextafter(d, INFINITY);

        if ((bits >> 52) == 0) {
            m = bits;
            e2 = -1074;
        }
        else {
            m = (bits & 0x000FFFFFFFFFFFFFULL) | 0x0010000000000000ULL;
            e2 = (int) (bits >> 52) - 1075;
        }

        even = ((m & 1) == 0) ? d : next;

        exp10 = strtod_decimal(2 * m + 1, e2 - 1, buf, &length);

        if (strtod_lexbor(buf, exp10) != even) {
            TEST_PRINTLN("Half way: %se%d", buf, exp10);
            test_eq_bool(false, true);
        }

        buf[length] = '1';
        buf[length + 1] = '\0';

        if (strtod_lexbor(buf, exp10 - 1) != next) {
            TEST_PRINTLN("Above: %se%d", buf, exp10 - 1);
            test_eq_bool(false, true);
        }

        memset(&buf[length], '0', 1000);
        buf[length + 1000] = '1';
        buf[length + 1001] = '\0';

        if (strtod_lexbor(buf, exp10 - 1001) != next) {
            TEST_PRINTLN("Above by far: %.*s...e%d", (int) length, buf,
                         exp10 - 1001);
            test_eq_bool(false, true);
        }

        buf[length + 1000] = '\0';

        if (strtod_lexbor(buf, exp10 - 1000) != even) {
            TEST_PRINTLN("Half way and zeros: %.*s...e%d", (int) length, buf,
                         exp10 - 1000);
            test_eq_bool(false, true);
        }

        buf[length] = '0';
        buf[length + 1] = '\0';
        strtod_decrement(buf, length + 1);

        if (strtod_lexbor(buf, exp10 - 1) != d) {
            TEST_PRINTLN("Below: %se%d", buf, exp10 - 1);
            test_eq_bool(false, true);
        }
    }
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(simple);
    TEST_ADD(exact);
    TEST_ADD(beyond);
    TEST_ADD(exponent_limits);
    TEST_ADD(halfway);

    TEST_RUN("lexbor/core/strtod");
    TEST_RELEASE();
}
