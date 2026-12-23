/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/simd.h>


#if defined(LEXBOR_SIMD)

static void
simd_fill(lxb_char_t *data, size_t length)
{
    size_t i;

    for (i = 0; i < length; i++) {
        data[i] = (lxb_char_t) (0xF0 - i * 7);
    }
}

TEST_BEGIN(load_part)
{
    size_t length, i;
    lxb_char_t *data;
    lxb_char_t buf[LEXBOR_SIMD_SIZE];

    for (length = 0; length < LEXBOR_SIMD_SIZE; length++) {
        data = lexbor_malloc(length + 1);
        test_ne(data, NULL);

        simd_fill(data + 1, length);
        lexbor_simd_store(buf, lexbor_simd_load_part(data + 1, length));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (i < length) ? data[1 + i] : 0x00);
        }

        lexbor_free(data);
    }
}
TEST_END

TEST_BEGIN(load_tail)
{
    size_t length, i;
    lxb_char_t *data;
    const lxb_char_t *p, *end;
    lxb_char_t buf[LEXBOR_SIMD_SIZE];

    data = lexbor_malloc(LEXBOR_SIMD_SIZE);
    test_ne(data, NULL);

    simd_fill(data, LEXBOR_SIMD_SIZE);
    end = data + LEXBOR_SIMD_SIZE;

    for (length = 0; length < LEXBOR_SIMD_SIZE; length++) {
        p = end - length;
        lexbor_simd_store(buf, lexbor_simd_load_tail(p, end));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (i < length) ? p[i] : 0x00);
        }
    }

    lexbor_free(data);
}
TEST_END

TEST_BEGIN(bytes)
{
    bool from, to;
    size_t i;
    unsigned c, n;
    lexbor_simd_t v;
    lxb_char_t data[LEXBOR_SIMD_SIZE], buf[LEXBOR_SIMD_SIZE];

    static const lxb_char_t range[][2] =
    {
        {'a', 'z'}, {0x00, 0x20}, {0x7F, 0xFF}, {'5', '5'}, {0x01, 0xFF},
        {0x00, 0xFE}, {0x7F, 0x20}, {0xFF, 0x00}, {0x80, 0x7E}
    };

    for (c = 0; c < 256; c++) {
        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            data[i] = (lxb_char_t) (c + i);
        }

        v = lexbor_simd_load(data);

        lexbor_simd_store(buf, lexbor_simd_eq(v, 0x80));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (data[i] == 0x80) ? 0xFF : 0x00);
        }

        lexbor_simd_store(buf, lexbor_simd_min(v, lexbor_simd_set(0x90)));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (data[i] < 0x90) ? data[i] : 0x90);
        }

        lexbor_simd_store(buf, lexbor_simd_not(lexbor_simd_or(
                               lexbor_simd_and(v, lexbor_simd_set(0x0F)),
                               lexbor_simd_set(0x20))));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (lxb_char_t) ~((data[i] & 0x0F) | 0x20));
        }

        for (n = 0; n < sizeof(range) / sizeof(range[0]); n++) {
            lexbor_simd_store(buf, lexbor_simd_range(v, range[n][0],
                                                     range[n][1]));

            for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
                from = data[i] >= range[n][0];
                to = data[i] <= range[n][1];

                if (range[n][0] <= range[n][1]) {
                    test_eq(buf[i], (from && to) ? 0xFF : 0x00);
                }
                else {
                    test_eq(buf[i], (from || to) ? 0xFF : 0x00);
                }
            }
        }
    }
}
TEST_END

TEST_BEGIN(mask)
{
    size_t i;
    uint64_t mask, before;
    unsigned bits, count, first, prefix;
    lxb_char_t data[LEXBOR_SIMD_SIZE];

    for (bits = 0; bits < 0x10000; bits++) {
        count = 0;
        first = LEXBOR_SIMD_SIZE;

        for (i = LEXBOR_SIMD_SIZE; i-- > 0;) {
            data[i] = 0x00;

            if (bits & (1u << i)) {
                data[i] = 0xFF;
                first = (unsigned) i;
                count += 1;
            }
        }

        mask = lexbor_simd_mask(lexbor_simd_load(data));
        test_eq(lexbor_simd_count(mask), count);

        if (bits == 0) {
            test_eq(mask, UINT64_C(0));
            continue;
        }

        test_eq(lexbor_simd_first(mask), first);

        before = lexbor_simd_before(mask) & LEXBOR_SIMD_ONES;
        prefix = lexbor_simd_count(before);
        test_eq(prefix, first);
    }
}
TEST_END

#if defined(LEXBOR_SIMD_NEON)

TEST_BEGIN(byte_class)
{
    size_t i;
    unsigned c;
    lxb_char_t data[LEXBOR_SIMD_SIZE], buf[LEXBOR_SIMD_SIZE];

    static const lxb_char_t low[16] =
    {
        0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80,
        0x03, 0x00, 0xFF, 0x81, 0x18, 0x24, 0x42, 0x55
    };

    static const lxb_char_t high[16] =
    {
        0xFF, 0x00, 0x01, 0x80, 0x0F, 0xF0, 0xAA, 0x55,
        0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x81, 0x7E
    };

    for (c = 0; c < 256; c++) {
        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            data[i] = (lxb_char_t) (c + i);
        }

        lexbor_simd_store(buf, lexbor_simd_class(lexbor_simd_load(data),
                                                 low, high));

        for (i = 0; i < LEXBOR_SIMD_SIZE; i++) {
            test_eq(buf[i], (low[data[i] & 0x0F] & high[data[i] >> 4]) ? 0xFF
                                                                       : 0x00);
        }
    }
}
TEST_END

#endif

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(load_part);
    TEST_ADD(load_tail);
    TEST_ADD(bytes);
    TEST_ADD(mask);
#if defined(LEXBOR_SIMD_NEON)
    TEST_ADD(byte_class);
#endif

    TEST_RUN("lexbor/core/simd");
    TEST_RELEASE();
}

#else

int
main(int argc, const char * argv[])
{
    return EXIT_SUCCESS;
}

#endif
