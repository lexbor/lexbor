/*
 * Copyright (C) 2018 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/array_obj.h>


typedef struct {
    char   *data;
    size_t len;
}
test_struct_t;


static size_t test_alloc_size;


static void *
test_malloc(size_t size)
{
    test_alloc_size = size;

    return malloc(size);
}

static void *
test_realloc(void *dst, size_t size)
{
    test_alloc_size = size;

    return realloc(dst, size);
}


TEST_BEGIN(init)
{
    lexbor_array_obj_t *array = lexbor_array_obj_create();
    lxb_status_t status = lexbor_array_obj_init(array, 32, sizeof(test_struct_t));

    test_eq(status, LXB_STATUS_OK);

    lexbor_array_obj_destroy(array, true);
}
TEST_END

TEST_BEGIN(init_alloc_size)
{
    lxb_status_t status;
    lexbor_array_obj_t array;

    test_alloc_size = 0;

    status = lexbor_memory_setup(test_malloc, test_realloc, calloc, free);
    test_eq(status, LXB_STATUS_OK);

    status = lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    (void) lexbor_memory_setup(malloc, realloc, calloc, free);

    test_eq(status, LXB_STATUS_OK);
    test_eq_size(test_alloc_size, 32 * sizeof(test_struct_t));

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(init_overflow)
{
    lxb_status_t status;
    lexbor_array_obj_t array = {0};

    status = lexbor_array_obj_init(&array, (SIZE_MAX / 2) + 2, 2);
    test_eq(status, LXB_STATUS_ERROR_OVERFLOW);
    test_eq(array.list, NULL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(init_null)
{
    lxb_status_t status = lexbor_array_obj_init(NULL, 32, sizeof(test_struct_t));
    test_eq(status, LXB_STATUS_ERROR_OBJECT_IS_NULL);
}
TEST_END

TEST_BEGIN(init_stack)
{
    lxb_status_t status;
    lexbor_array_obj_t array;

    status = lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));
    test_eq(status, LXB_STATUS_OK);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(clean)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    lexbor_array_obj_push(&array);
    test_eq_size(lexbor_array_obj_length(&array), 1UL);

    lexbor_array_obj_clean(&array);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(push)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    test_struct_t *entry = lexbor_array_obj_push(&array);
    test_ne(entry, NULL);

    test_eq_size(lexbor_array_obj_length(&array), 1UL);
    test_eq(lexbor_array_obj_get(&array, 0), entry);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(push_grow)
{
    size_t i;
    test_struct_t *entry;
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 128, sizeof(test_struct_t));

    for (i = 0; i < 257; i++) {
        entry = lexbor_array_obj_push(&array);
        test_ne(entry, NULL);

        entry->len = i;
    }

    for (; i < 513; i++) {
        entry = lexbor_array_obj_push_wo_cls(&array);
        test_ne(entry, NULL);

        entry->len = i;
    }

    test_eq_size(lexbor_array_obj_length(&array), 513UL);
    test_eq_size(lexbor_array_obj_size(&array), 1024UL);

    for (i = 0; i < 513; i++) {
        entry = lexbor_array_obj_get(&array, i);
        test_eq_size(entry->len, i);
    }

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(push_n)
{
    test_struct_t *entry;
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    entry = lexbor_array_obj_push_n(&array, 200);
    test_ne(entry, NULL);
    test_eq(lexbor_array_obj_get(&array, 0), entry);
    test_eq_size(lexbor_array_obj_length(&array), 200UL);

    memset(entry, 0, 200 * sizeof(test_struct_t));

    entry = lexbor_array_obj_push_n(&array, 100);
    test_ne(entry, NULL);
    test_eq(lexbor_array_obj_get(&array, 200), entry);
    test_eq_size(lexbor_array_obj_length(&array), 300UL);

    memset(entry, 0, 100 * sizeof(test_struct_t));

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(push_n_overflow)
{
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_ne(lexbor_array_obj_push_n(&array, 10), NULL);

    test_eq(lexbor_array_obj_push_n(&array, SIZE_MAX), NULL);
    test_eq(lexbor_array_obj_push_n(&array, SIZE_MAX - 5), NULL);
    test_eq(lexbor_array_obj_push_n(&array, SIZE_MAX - 10), NULL);

    test_eq_size(lexbor_array_obj_length(&array), 10UL);
    test_eq_size(lexbor_array_obj_size(&array), 32UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(pop)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_struct_t *entry = lexbor_array_obj_push(&array);
    test_ne(entry, NULL);

    test_eq(lexbor_array_obj_pop(&array), entry);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(pop_if_empty)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_eq_size(lexbor_array_obj_length(&array), 0UL);
    test_eq(lexbor_array_obj_pop(&array), NULL);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(get)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_eq(lexbor_array_obj_get(&array, 1), NULL);
    test_eq(lexbor_array_obj_get(&array, 0), NULL);

    test_struct_t *entry = lexbor_array_obj_push(&array);
    test_ne(entry, NULL);

    test_eq(lexbor_array_obj_get(&array, 0), entry);
    test_eq(lexbor_array_obj_get(&array, 1), NULL);
    test_eq(lexbor_array_obj_get(&array, 1000), NULL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(delete)
{
    test_struct_t *entry;
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    for (size_t i = 0; i < 10; i++) {
        entry = lexbor_array_obj_push(&array);
        entry->data = (char *) i;
        entry->len = i;
    }

    test_eq_size(lexbor_array_obj_length(&array), 10UL);

    lexbor_array_obj_delete(&array, 10, 100);
    test_eq_size(lexbor_array_obj_length(&array), 10UL);

    lexbor_array_obj_delete(&array, 100, 1);
    test_eq_size(lexbor_array_obj_length(&array), 10UL);

    lexbor_array_obj_delete(&array, 100, 0);
    test_eq_size(lexbor_array_obj_length(&array), 10UL);

    for (size_t i = 0; i < 10; i++) {
        entry = lexbor_array_obj_get(&array, i);
        test_eq(entry->data, (void *) i);
        test_eq_size(entry->len, i);
    }

    lexbor_array_obj_delete(&array, 4, 4);
    test_eq_size(lexbor_array_obj_length(&array), 6UL);

    lexbor_array_obj_delete(&array, 4, 0);
    test_eq_size(lexbor_array_obj_length(&array), 6UL);

    lexbor_array_obj_delete(&array, 0, 0);
    test_eq_size(lexbor_array_obj_length(&array), 6UL);

    entry = lexbor_array_obj_get(&array, 0);
    test_eq(entry->data, (void *) 0);
    test_eq_size(entry->len, 0UL);

    entry = lexbor_array_obj_get(&array, 1);
    test_eq(entry->data, (void *) 1);
    test_eq_size(entry->len, 1UL);

    entry = lexbor_array_obj_get(&array, 2);
    test_eq(entry->data, (void *) 2);
    test_eq_size(entry->len, 2UL);

    entry = lexbor_array_obj_get(&array, 3);
    test_eq(entry->data, (void *) 3);
    test_eq_size(entry->len, 3UL);

    entry = lexbor_array_obj_get(&array, 4);
    test_eq(entry->data, (void *) 8);
    test_eq_size(entry->len, 8UL);

    entry = lexbor_array_obj_get(&array, 5);
    test_eq(entry->data, (void *) 9);
    test_eq_size(entry->len, 9UL);

    lexbor_array_obj_delete(&array, 0, 1);
    test_eq_size(lexbor_array_obj_length(&array), 5UL);

    entry = lexbor_array_obj_get(&array, 0);
    test_eq(entry->data, (void *) 1);
    test_eq_size(entry->len, 1UL);

    entry = lexbor_array_obj_get(&array, 1);
    test_eq(entry->data, (void *) 2);
    test_eq_size(entry->len, 2UL);

    entry = lexbor_array_obj_get(&array, 2);
    test_eq(entry->data, (void *) 3);
    test_eq_size(entry->len, 3UL);

    entry = lexbor_array_obj_get(&array, 3);
    test_eq(entry->data, (void *) 8);
    test_eq_size(entry->len, 8UL);

    entry = lexbor_array_obj_get(&array, 4);
    test_eq(entry->data, (void *) 9);
    test_eq_size(entry->len, 9UL);

    lexbor_array_obj_delete(&array, 1, 1000);
    test_eq_size(lexbor_array_obj_length(&array), 1UL);

    entry = lexbor_array_obj_get(&array, 0);
    test_eq(entry->data, (void *) 1);
    test_eq_size(entry->len, 1UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(delete_moves_remaining_only)
{
    test_struct_t *entry;
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    for (size_t i = 0; i < 12; i++) {
        entry = lexbor_array_obj_push(&array);
        entry->data = (char *) i;
        entry->len = i;
    }

    /* Entries 10 and 11 stay in memory after the last entry. */
    lexbor_array_obj_pop(&array);
    lexbor_array_obj_pop(&array);

    lexbor_array_obj_delete(&array, 0, 1);
    test_eq_size(lexbor_array_obj_length(&array), 9UL);

    for (size_t i = 0; i < 9; i++) {
        entry = lexbor_array_obj_get(&array, i);
        test_eq(entry->data, (void *) (i + 1));
        test_eq_size(entry->len, i + 1);
    }

    entry = (test_struct_t *) (array.list + (10 * array.struct_size));
    test_eq(entry->data, (void *) 10);
    test_eq_size(entry->len, 10UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(delete_if_empty)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    lexbor_array_obj_delete(&array, 0, 0);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_delete(&array, 1, 0);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_delete(&array, 1, 1);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_delete(&array, 100, 1);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_delete(&array, 10, 100);
    test_eq_size(lexbor_array_obj_length(&array), 0UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(expand)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_ne(lexbor_array_obj_expand(&array, 128), NULL);
    test_eq_size(lexbor_array_obj_size(&array), 128UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(expand_alloc_size)
{
    lxb_status_t status;
    lexbor_array_obj_t array;

    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_alloc_size = 0;

    status = lexbor_memory_setup(test_malloc, test_realloc, calloc, free);
    test_eq(status, LXB_STATUS_OK);

    test_ne(lexbor_array_obj_expand(&array, 128), NULL);

    (void) lexbor_memory_setup(malloc, realloc, calloc, free);

    test_eq_size(lexbor_array_obj_size(&array), 128UL);
    test_eq_size(test_alloc_size, 128 * sizeof(test_struct_t));

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(expand_overflow)
{
    lxb_status_t status;
    lexbor_array_obj_t array;

    status = lexbor_array_obj_init(&array, 32, 2);
    test_eq(status, LXB_STATUS_OK);

    test_eq(lexbor_array_obj_expand(&array, (SIZE_MAX / 2) + 2), NULL);
    test_eq_size(lexbor_array_obj_size(&array), 32UL);

    lexbor_array_obj_destroy(&array, false);
}
TEST_END

TEST_BEGIN(destroy)
{
    lexbor_array_obj_t *array = lexbor_array_obj_create();
    lexbor_array_obj_init(array, 32, sizeof(test_struct_t));

    test_eq(lexbor_array_obj_destroy(array, true), NULL);

    array = lexbor_array_obj_create();
    lexbor_array_obj_init(array, 32, sizeof(test_struct_t));

    test_eq(lexbor_array_obj_destroy(array, false), array);
    test_eq(lexbor_array_obj_destroy(array, true), NULL);
    test_eq(lexbor_array_obj_destroy(NULL, false), NULL);
}
TEST_END

TEST_BEGIN(destroy_stack)
{
    lexbor_array_obj_t array;
    lexbor_array_obj_init(&array, 32, sizeof(test_struct_t));

    test_eq(lexbor_array_obj_destroy(&array, false), &array);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(init);
    TEST_ADD(init_alloc_size);
    TEST_ADD(init_overflow);
    TEST_ADD(init_null);
    TEST_ADD(init_stack);
    TEST_ADD(clean);
    TEST_ADD(push);
    TEST_ADD(push_grow);
    TEST_ADD(push_n);
    TEST_ADD(push_n_overflow);
    TEST_ADD(pop);
    TEST_ADD(pop_if_empty);
    TEST_ADD(delete);
    TEST_ADD(delete_moves_remaining_only);
    TEST_ADD(delete_if_empty);
    TEST_ADD(expand);
    TEST_ADD(expand_alloc_size);
    TEST_ADD(expand_overflow);
    TEST_ADD(destroy);
    TEST_ADD(destroy_stack);

    TEST_RUN("lexbor/core/array_obj");
    TEST_RELEASE();
}
