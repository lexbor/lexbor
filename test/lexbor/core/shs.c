/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/shs.h>


static const lexbor_shs_entry_t test_table[] = {
    {NULL, NULL, 1, 0},
    {"a", "a", 1, 0}
};


TEST_BEGIN(empty_key)
{
    lxb_char_t *key;

    key = lexbor_malloc(1);
    test_ne(key, NULL);

    key[0] = 'a';

    test_ne(lexbor_shs_entry_get_static(test_table, key, 1), NULL);
    test_ne(lexbor_shs_entry_get_lower_static(test_table, key, 1), NULL);

    test_eq(lexbor_shs_entry_get_static(test_table, key, 0), NULL);
    test_eq(lexbor_shs_entry_get_lower_static(test_table, key, 0), NULL);
    test_eq(lexbor_shs_entry_get_upper_static(test_table, key, 0), NULL);

    lexbor_free(key);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(empty_key);

    TEST_RUN("lexbor/core/shs");
    TEST_RELEASE();
}
