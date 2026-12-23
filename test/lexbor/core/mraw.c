/*
 * Copyright (C) 2018 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/mraw.h>

#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    #include <sanitizer/asan_interface.h>
#endif


#define TEST_SIZES 160


static size_t test_line_length;
static size_t test_line[1024];


static void *
test_malloc_fail(size_t size)
{
    return NULL;
}

static void *
test_malloc_line(size_t size)
{
    void *data;

    if (size < 1024) {
        return malloc(size);
    }

    size = lexbor_mem_align(size);

    if (size > sizeof(test_line) - test_line_length) {
        return NULL;
    }

    data = (lxb_char_t *) test_line + test_line_length;
    test_line_length += size;

    return data;
}

static void
test_free_line(void *data)
{
    if ((size_t *) data < test_line
        || (size_t *) data >= test_line + sizeof(test_line) / sizeof(size_t))
    {
        free(data);
    }
}


TEST_BEGIN(init)
{
    lexbor_mraw_t *mraw = lexbor_mraw_create();
    lxb_status_t status = lexbor_mraw_init(mraw, 1024);

    test_eq(status, LXB_STATUS_OK);

    lexbor_mraw_destroy(mraw, true);
}
TEST_END

TEST_BEGIN(init_null)
{
    lxb_status_t status = lexbor_mraw_init(NULL, 1024);
    test_eq(status, LXB_STATUS_ERROR_OBJECT_IS_NULL);
}
TEST_END

TEST_BEGIN(init_stack)
{
    lexbor_mraw_t mraw;
    lxb_status_t status = lexbor_mraw_init(&mraw, 1024);

    test_eq(status, LXB_STATUS_OK);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(init_args)
{
    lexbor_mraw_t mraw = {0};
    lxb_status_t status;

    status = lexbor_mraw_init(&mraw, 0);
    test_eq(status, LXB_STATUS_ERROR_WRONG_ARGS);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    void *data = lexbor_mraw_alloc(&mraw, 127);
    test_ne(data, NULL);

    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(127));

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length,
                 lexbor_mem_align(127) + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size,
                 lexbor_mem_align(1024) + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);

    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc_eq)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    void *data = lexbor_mraw_alloc(&mraw, 1024);
    test_ne(data, NULL);

    test_eq_size(lexbor_mraw_data_size(data), 1024UL);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);

    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc_overflow_if_len_0)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    void *data = lexbor_mraw_alloc(&mraw, 1025);
    test_ne(data, NULL);

    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(1025));

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length,
                 lexbor_mem_align(1025) + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size,
                 lexbor_mem_align(1025) + lexbor_mem_align(1024)
                 + (2 * lexbor_mraw_meta_size()));

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc_overflow_if_len_0_failure)
{
    uint8_t *one, *two, *three;
    lxb_status_t status;
    lexbor_mraw_t mraw = {0};

    status = lexbor_mraw_init(&mraw, 1024);
    test_eq(status, LXB_STATUS_OK);

    status = lexbor_memory_setup(test_malloc_fail, realloc, calloc, free);
    test_eq(status, LXB_STATUS_OK);

    one = lexbor_mraw_alloc(&mraw, 1025);

    (void) lexbor_memory_setup(malloc, realloc, calloc, free);

    test_eq(one, NULL);

    two = lexbor_mraw_alloc(&mraw, 16);
    test_eq(two, mraw.mem->chunk->data + lexbor_mraw_meta_size());
    test_eq_size(lexbor_mraw_data_size(two), 16UL);

    memset(two, 0xAA, 16);

    three = lexbor_mraw_alloc(&mraw, 1025);
    test_ne(three, NULL);
    test_eq_size(lexbor_mraw_data_size(three), lexbor_mem_align(1025));

    memset(three, 0xBB, 1025);

    test_eq_size(lexbor_mraw_reference_count(&mraw), 2UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc_overflow_if_len_not_0)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    void *data = lexbor_mraw_alloc(&mraw, 13);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(13));

    data = lexbor_mraw_alloc(&mraw, 1025);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(1025));

    test_eq_size(mraw.mem->chunk_first->length, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk_first->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk_length, 2UL);
    test_eq_size(mraw.mem->chunk->length,
                 lexbor_mem_align(1025) + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size,
                 lexbor_mem_align(1025) + lexbor_mem_align(1024)
                 + (2 * lexbor_mraw_meta_size()));

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq_size(mraw.cache->root->size,
                 (lexbor_mem_align(1024) + lexbor_mraw_meta_size())  /* Init size. */
                 - (lexbor_mem_align(13) + lexbor_mraw_meta_size()) /* First alloc size. */
                 - lexbor_mraw_meta_size());                        /* Insert meta before
                                                                     * append to cache.
                                                                     */
    test_ne(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_alloc_if_len_not_0)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    void *data = lexbor_mraw_alloc(&mraw, 8);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(8));

    data = lexbor_mraw_alloc(&mraw, 1016 - lexbor_mraw_meta_size());
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 1016 - lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, mraw.mem->chunk->length);

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 256);
    test_ne(new_data, NULL);
    test_eq_size(lexbor_mraw_data_size(new_data), 256UL);

    test_eq(data, new_data);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 256UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_eq)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 128);
    test_ne(new_data, NULL);
    test_eq_size(lexbor_mraw_data_size(new_data), 128UL);

    test_eq(data, new_data);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 128UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_tail_0)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 0);
    test_eq(new_data, NULL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 0UL);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 0UL);
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_tail_0_poison)
{
#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    uint8_t *data;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_int(__asan_address_is_poisoned(data), 0);

    test_eq(lexbor_mraw_realloc(&mraw, data, 0), NULL);
    test_eq_size(mraw.mem->chunk->length, 0UL);

    test_eq_int(__asan_address_is_poisoned(data), 1);
    test_eq_int(__asan_address_is_poisoned(data + 127), 1);

    lexbor_mraw_destroy(&mraw, false);
#endif
}
TEST_END

TEST_BEGIN(mraw_realloc_tail_n)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 1024);
    test_ne(new_data, NULL);
    test_eq_size(lexbor_mraw_data_size(new_data), 1024UL);

    test_ne(data, new_data);

    test_eq_size(mraw.mem->chunk_length, 2UL);
    test_eq_size(mraw.mem->chunk->length, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq_size(mraw.cache->root->size, (1024 + lexbor_mraw_meta_size())
                 - (128UL + lexbor_mraw_meta_size())
                 - lexbor_mraw_meta_size());

    test_ne(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_tail_less)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 16);
    test_ne(new_data, NULL);
    test_eq_size(lexbor_mraw_data_size(new_data), 16UL);

    test_eq(data, new_data);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 16UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_tail_great)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 128UL);

    uint8_t *new_data = lexbor_mraw_realloc(&mraw, data, 2046);
    test_ne(new_data, NULL);
    test_eq_size(lexbor_mraw_data_size(new_data), lexbor_mem_align(2046));

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length,
                 lexbor_mem_align(2046) + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->size,
                 lexbor_mem_align(2046) + 1024UL + (2 * lexbor_mraw_meta_size()));

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *one = lexbor_mraw_alloc(&mraw, 128);
    test_ne(one, NULL);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);

    uint8_t *two = lexbor_mraw_alloc(&mraw, 13);
    test_ne(two, NULL);
    test_eq_size(lexbor_mraw_data_size(two), lexbor_mem_align(13));

    uint8_t *three = lexbor_mraw_realloc(&mraw, one, 256);
    test_ne(three, NULL);
    test_eq_size(lexbor_mraw_data_size(three), 256UL);

    test_ne(one, three);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 128UL + lexbor_mraw_meta_size()
                 + lexbor_mem_align(13) + lexbor_mraw_meta_size()
                 + 256UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    test_eq(lexbor_mraw_alloc(&mraw, 128), one);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);
    test_eq_size(mraw.cache->tree_length, 0UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n_0)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *one = lexbor_mraw_alloc(&mraw, 128);
    test_ne(one, NULL);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);

    uint8_t *two = lexbor_mraw_alloc(&mraw, 13);
    test_ne(two, NULL);
    test_eq_size(lexbor_mraw_data_size(two), lexbor_mem_align(13));

    uint8_t *three = lexbor_mraw_realloc(&mraw, one, 0);
    test_eq(three, NULL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 1UL);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->length, 128UL + lexbor_mraw_meta_size()
                 + lexbor_mem_align(13) + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    test_eq(lexbor_mraw_alloc(&mraw, 128), one);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);
    test_eq_size(mraw.cache->tree_length, 0UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n_less)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *one = lexbor_mraw_alloc(&mraw, 128);
    test_ne(one, NULL);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);

    uint8_t *two = lexbor_mraw_alloc(&mraw, 256);
    test_ne(two, NULL);
    test_eq_size(lexbor_mraw_data_size(two), 256UL);

    uint8_t *three = lexbor_mraw_realloc(&mraw, one, 51);
    test_ne(three, NULL);
    test_eq_size(lexbor_mraw_data_size(three), lexbor_mem_align(51));

    test_eq(one, three);

    test_eq_size(mraw.cache->tree_length, 1UL);

    size_t size = (128UL + lexbor_mraw_meta_size())
    - (lexbor_mem_align(51) + lexbor_mraw_meta_size())
    - lexbor_mraw_meta_size();

    uint8_t *four = lexbor_mraw_alloc(&mraw, size);
    test_eq(four, one + lexbor_mem_align(51) + lexbor_mraw_meta_size());
    test_eq_size(lexbor_mraw_data_size(four), size);

    test_eq_size(mraw.mem->chunk_length, 1UL);
    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->length, 128UL + lexbor_mraw_meta_size()
                 + 256UL + lexbor_mraw_meta_size());

    test_eq(mraw.mem->chunk, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n_less_keep_data)
{
    size_t i;
    uint8_t *one, *two, *three, *four;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    /* Retained part is larger than the released one. */
    one = lexbor_mraw_alloc(&mraw, 256);
    test_ne(one, NULL);

    two = lexbor_mraw_alloc(&mraw, 64);
    test_ne(two, NULL);

    memset(one, 0xAA, 256);
    memset(two, 0xBB, 64);

    three = lexbor_mraw_realloc(&mraw, one, 192);
    test_eq(three, one);
    test_eq_size(lexbor_mraw_data_size(one), 192UL);

    for (i = 0; i < 192; i++) {
        test_eq(one[i], 0xAA);
    }

    test_eq_size(mraw.cache->tree_length, 1UL);

    four = lexbor_mraw_alloc(&mraw, 64UL - lexbor_mraw_meta_size());
    test_eq(four, one + 192 + lexbor_mraw_meta_size());
    test_eq_size(lexbor_mraw_data_size(four),
                 64UL - lexbor_mraw_meta_size());

    memset(four, 0xCC, 64UL - lexbor_mraw_meta_size());

    for (i = 0; i < 192; i++) {
        test_eq(one[i], 0xAA);
    }

    for (i = 0; i < 64; i++) {
        test_eq(two[i], 0xBB);
    }

    test_eq_size(lexbor_mraw_data_size(one), 192UL);
    test_eq_size(lexbor_mraw_data_size(two), 64UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n_less_keep_next)
{
    size_t i;
    uint8_t *one, *two, *three, *four;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    /* Released part is larger than the retained one. */
    one = lexbor_mraw_alloc(&mraw, 128);
    test_ne(one, NULL);

    two = lexbor_mraw_alloc(&mraw, 256);
    test_ne(two, NULL);

    memset(one, 0xAA, 128);
    memset(two, 0xBB, 256);

    three = lexbor_mraw_realloc(&mraw, one, 8);
    test_eq(three, one);
    test_eq_size(lexbor_mraw_data_size(one), 8UL);

    for (i = 0; i < 256; i++) {
        test_eq(two[i], 0xBB);
    }

    test_eq_size(mraw.cache->tree_length, 1UL);

    four = lexbor_mraw_alloc(&mraw, 120UL - lexbor_mraw_meta_size());
    test_eq(four, one + 8 + lexbor_mraw_meta_size());
    test_eq(four + lexbor_mraw_data_size(four),
            two - lexbor_mraw_meta_size());

    memset(four, 0xCC, 120UL - lexbor_mraw_meta_size());

    for (i = 0; i < 8; i++) {
        test_eq(one[i], 0xAA);
    }

    for (i = 0; i < 256; i++) {
        test_eq(two[i], 0xBB);
    }

    test_eq_size(lexbor_mraw_data_size(one), 8UL);
    test_eq_size(lexbor_mraw_data_size(two), 256UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_realloc_n_great)
{
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    uint8_t *one = lexbor_mraw_alloc(&mraw, 128);
    test_ne(one, NULL);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);

    uint8_t *two = lexbor_mraw_alloc(&mraw, 256);
    test_ne(two, NULL);
    test_eq_size(lexbor_mraw_data_size(two), 256UL);

    uint8_t *three = lexbor_mraw_realloc(&mraw, one, 1000);
    test_ne(three, NULL);
    test_eq_size(lexbor_mraw_data_size(three), 1000UL);

    test_ne(one, three);

    test_eq_size(mraw.cache->tree_length, 2UL);

    size_t size = (1024 + lexbor_mraw_meta_size())
    - (128UL + lexbor_mraw_meta_size())
    - (256UL + lexbor_mraw_meta_size())
    - lexbor_mraw_meta_size();

    test_eq(lexbor_mraw_alloc(&mraw, 128), one);
    test_eq_size(lexbor_mraw_data_size(one), 128UL);

    uint8_t *four = lexbor_mraw_alloc(&mraw, size);
    test_eq(four, two + 256 + lexbor_mraw_meta_size());
    test_eq_size(lexbor_mraw_data_size(four), size);

    test_eq_size(mraw.mem->chunk_length, 2UL);
    test_eq_size(mraw.mem->chunk_first->size, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk_first->length, 1024UL + lexbor_mraw_meta_size());

    test_eq_size(mraw.mem->chunk->size, 1024UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.mem->chunk->length, 1000UL + lexbor_mraw_meta_size());

    test_ne(mraw.mem->chunk, mraw.mem->chunk_first);

    test_eq(mraw.mem->chunk_first->next, mraw.mem->chunk);
    test_eq(mraw.mem->chunk->prev, mraw.mem->chunk_first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_free_last)
{
    uint8_t *first, *last;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    first = lexbor_mraw_alloc(&mraw, 64);
    test_ne(first, NULL);

    last = lexbor_mraw_alloc(&mraw, 128);
    test_ne(last, NULL);

    test_eq(lexbor_mraw_free_last(&mraw, last), NULL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 1UL);
    test_eq_size(mraw.mem->chunk->length, 64UL + lexbor_mraw_meta_size());
    test_eq_size(mraw.cache->tree_length, 0UL);

    test_eq(lexbor_mraw_alloc(&mraw, 128), last);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_free_last_not_last)
{
    size_t length;
    uint8_t *first, *last;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    first = lexbor_mraw_alloc(&mraw, 64);
    test_ne(first, NULL);

    last = lexbor_mraw_alloc(&mraw, 128);
    test_ne(last, NULL);

    length = mraw.mem->chunk->length;

    test_eq(lexbor_mraw_free_last(&mraw, first), NULL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 1UL);
    test_eq_size(mraw.mem->chunk->length, length);
    test_eq_size(mraw.cache->tree_length, 1UL);

    test_eq(lexbor_mraw_alloc(&mraw, 64), first);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_free_last_poison)
{
#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    uint8_t *data;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    data = lexbor_mraw_alloc(&mraw, 128);
    test_ne(data, NULL);
    test_eq_int(__asan_address_is_poisoned(data), 0);

    test_eq(lexbor_mraw_free_last(&mraw, data), NULL);
    test_eq_size(mraw.mem->chunk->length, 0UL);

    test_eq_int(__asan_address_is_poisoned(data), 1);
    test_eq_int(__asan_address_is_poisoned(data + 127), 1);

    lexbor_mraw_destroy(&mraw, false);
#endif
}
TEST_END

TEST_BEGIN(mraw_free)
{
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_calloc(&mraw, 23);
    test_ne(data, NULL);

    lexbor_mraw_free(&mraw, data);

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 0UL);

    test_eq(lexbor_mraw_alloc(&mraw, 5), data);
    test_eq_size(lexbor_mraw_data_size(data), lexbor_mem_align(23));
    test_eq_size(mraw.cache->tree_length, 0UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_free_poison)
{
#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    size_t i, k;
    uint8_t *data, *last;
    lexbor_mraw_t mraw = {0};

    static const size_t sizes[] = {8, 64, 256, 504, 512, 4096};

    lexbor_mraw_init(&mraw, 1024 * 16);

    for (i = 0; i < sizeof(sizes) / sizeof(size_t); i++) {
        data = lexbor_mraw_alloc(&mraw, sizes[i]);
        test_ne(data, NULL);

        last = lexbor_mraw_alloc(&mraw, 8);
        test_ne(last, NULL);

        lexbor_mraw_free(&mraw, data);

        for (k = 0; k < sizes[i] + lexbor_mraw_meta_size(); k++) {
            test_ne(__asan_address_is_poisoned(data + k
                                               - lexbor_mraw_meta_size()), 0);
        }

        test_eq(lexbor_mraw_alloc(&mraw, sizes[i]), data);

        for (k = 0; k < sizes[i] + lexbor_mraw_meta_size(); k++) {
            test_eq(__asan_address_is_poisoned(data + k
                                               - lexbor_mraw_meta_size()), 0);
        }
    }

    lexbor_mraw_destroy(&mraw, false);
#endif
}
TEST_END

TEST_BEGIN(mraw_free_closest)
{
    size_t i, k, n, size, live, length;
    uint32_t random;
    lexbor_mraw_t mraw = {0};
    size_t count[TEST_SIZES + 1];
    uint8_t *slots[256];

    lexbor_mraw_init(&mraw, 1024 * 1024 * 16);

    live = 0;
    length = 0;
    random = 1;

    memset(count, 0x00, sizeof(count));
    memset(slots, 0x00, sizeof(slots));

    for (i = 0; i < 100000; i++) {
        random = random * 1103515245 + 12345;
        n = (random >> 16) % 256;

        if (slots[n] != NULL) {
            size = lexbor_mraw_data_size(slots[n]);

            for (k = 0; k < size; k++) {
                test_eq(slots[n][k], (uint8_t) n);
            }

            lexbor_mraw_free(&mraw, slots[n]);
            slots[n] = NULL;

            count[size / LEXBOR_MEM_ALIGN_STEP]++;
            length++;
            live--;
        }
        else {
            random = random * 1103515245 + 12345;
            size = (random >> 16) % (TEST_SIZES * LEXBOR_MEM_ALIGN_STEP);
            size = lexbor_mem_align(size);

            slots[n] = lexbor_mraw_alloc(&mraw, size);
            test_ne(slots[n], NULL);

            k = size / LEXBOR_MEM_ALIGN_STEP;

            while (k <= TEST_SIZES && count[k] == 0) {
                k++;
            }

            if (k <= TEST_SIZES) {
                size = k * LEXBOR_MEM_ALIGN_STEP;
                count[k]--;
                length--;
            }

            test_eq_size(lexbor_mraw_data_size(slots[n]), size);

            memset(slots[n], (int) n, size);
            live++;
        }

        test_eq_size(mraw.cache->tree_length, length);
        test_eq_size(lexbor_mraw_reference_count(&mraw), live);
    }

    test_eq_size(mraw.mem->chunk_length, 1UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_calloc)
{
    lexbor_mraw_t mraw = {0};
    lexbor_mraw_init(&mraw, 1024);

    uint8_t *data = lexbor_mraw_calloc(&mraw, 1024);
    test_ne(data, NULL);
    test_eq_size(lexbor_mraw_data_size(data), 1024UL);

    for (size_t i = 0; i < 1024; i++) {
        test_eq(data[i], 0x00);
    }

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_join)
{
    uint8_t *one, *two, *three;
    size_t size;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    one = lexbor_mraw_alloc(&mraw, 24);
    test_ne(one, NULL);

    two = lexbor_mraw_alloc(&mraw, 40);
    test_ne(two, NULL);

    three = lexbor_mraw_alloc(&mraw, 16);
    test_ne(three, NULL);

    memset(one, 'a', 24);
    memset(two, 'b', 40);
    memset(three, 'c', 16);

    test_eq(lexbor_mraw_join(&mraw, one, three), false);
    test_eq(lexbor_mraw_join(&mraw, two, one), false);
    test_eq(lexbor_mraw_join(&mraw, one, one), false);

    test_eq_size(lexbor_mraw_reference_count(&mraw), 3UL);
    test_eq_size(lexbor_mraw_data_size(one), 24UL);
    test_eq_size(lexbor_mraw_data_size(two), 40UL);

    test_eq(lexbor_mraw_join(&mraw, one, two), true);

    size = 24 + lexbor_mraw_meta_size() + 40;

    test_eq_size(lexbor_mraw_reference_count(&mraw), 2UL);
    test_eq_size(lexbor_mraw_data_size(one), size);
    test_eq_size(lexbor_mraw_data_size(three), 16UL);

    test_eq(lexbor_mraw_join(&mraw, one, three), true);

    size += lexbor_mraw_meta_size() + 16;

    test_eq_size(lexbor_mraw_reference_count(&mraw), 1UL);
    test_eq_size(lexbor_mraw_data_size(one), size);

    test_eq(one[23], 'a');
    test_eq(two[39], 'b');
    test_eq(three[15], 'c');

    lexbor_mraw_free(&mraw, one);

    test_eq_size(lexbor_mraw_reference_count(&mraw), 0UL);
    test_eq(lexbor_mraw_alloc(&mraw, size), one);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(mraw_join_chunks)
{
    uint8_t *one, *two;
    size_t size;
    lxb_status_t status;
    lexbor_mraw_t mraw = {0};

    test_line_length = 0;

    status = lexbor_memory_setup(test_malloc_line, realloc, calloc,
                                 test_free_line);
    test_eq(status, LXB_STATUS_OK);

    lexbor_mraw_init(&mraw, 1024);

    size = mraw.mem->chunk->size - lexbor_mraw_meta_size();

    one = lexbor_mraw_alloc(&mraw, size);
    test_ne(one, NULL);

    two = lexbor_mraw_alloc(&mraw, size);
    test_ne(two, NULL);

    test_eq_size(mraw.mem->chunk_length, 2UL);
    test_eq(lexbor_mraw_join(&mraw, one, two), false);
    test_eq_size(lexbor_mraw_data_size(one), size);

    lexbor_mraw_destroy(&mraw, false);

    status = lexbor_memory_setup(malloc, realloc, calloc, free);
    test_eq(status, LXB_STATUS_OK);
}
TEST_END

TEST_BEGIN(mraw_chunk_guard)
{
    uint8_t *data;
    size_t size;
    lexbor_mraw_t mraw = {0};

    lexbor_mraw_init(&mraw, 1024);

    size = mraw.mem->chunk->size - lexbor_mraw_meta_size();

    data = lexbor_mraw_alloc(&mraw, size);
    test_ne(data, NULL);

#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    test_eq(__asan_address_is_poisoned(data + size - 1), 0);
    test_ne(__asan_address_is_poisoned(data + size), 0);
#endif

    data = lexbor_mraw_realloc(&mraw, data, size * 3);
    test_ne(data, NULL);

    memset(data, 'a', size * 3);

#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    test_ne(__asan_address_is_poisoned(mraw.mem->chunk->data
                                       + mraw.mem->chunk->size), 0);
#endif

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(clean)
{
    lexbor_mraw_t mraw;
    lexbor_mraw_init(&mraw, 1024);

    lexbor_mraw_clean(&mraw);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(clean_free)
{
    uint8_t *one, *two, *three;
    lexbor_mraw_t mraw;

    lexbor_mraw_init(&mraw, 4096);

    one = lexbor_mraw_alloc(&mraw, 64);
    test_ne(one, NULL);

    two = lexbor_mraw_alloc(&mraw, 64);
    test_ne(two, NULL);

    three = lexbor_mraw_alloc(&mraw, 1024);
    test_ne(three, NULL);

    lexbor_mraw_free(&mraw, two);
    lexbor_mraw_free(&mraw, three);

    test_eq_size(mraw.cache->tree_length, 2UL);

    lexbor_mraw_clean(&mraw);

    test_eq_size(mraw.cache->tree_length, 0UL);
    test_eq_size(lexbor_mraw_reference_count(&mraw), 0UL);

    test_eq(lexbor_mraw_alloc(&mraw, 64), one);
    test_eq(lexbor_mraw_alloc(&mraw, 64), two);
    test_eq(lexbor_mraw_alloc(&mraw, 1024), three);

    lexbor_mraw_free(&mraw, one);

    test_eq_size(mraw.cache->tree_length, 1UL);
    test_eq(lexbor_mraw_alloc(&mraw, 64), one);
    test_eq_size(mraw.cache->tree_length, 0UL);

    lexbor_mraw_destroy(&mraw, false);
}
TEST_END

TEST_BEGIN(destroy)
{
    lexbor_mraw_t *mraw = lexbor_mraw_create();
    lexbor_mraw_init(mraw, 1024);

    test_eq(lexbor_mraw_destroy(mraw, true), NULL);

    mraw = lexbor_mraw_create();
    lexbor_mraw_init(mraw, 1021);

    test_eq(lexbor_mraw_destroy(mraw, false), mraw);
    test_eq(lexbor_mraw_destroy(mraw, true), NULL);
    test_eq(lexbor_mraw_destroy(NULL, false), NULL);
}
TEST_END

TEST_BEGIN(destroy_stack)
{
    lexbor_mraw_t mraw;
    lexbor_mraw_init(&mraw, 1023);

    test_eq(lexbor_mraw_destroy(&mraw, false), &mraw);
}
TEST_END

int
main(int argc, const char * argv[])
{
    TEST_INIT();

    TEST_ADD(init);
    TEST_ADD(init_null);
    TEST_ADD(init_stack);
    TEST_ADD(init_args);
    TEST_ADD(mraw_alloc);
    TEST_ADD(mraw_alloc_eq);
    TEST_ADD(mraw_alloc_overflow_if_len_0);
    TEST_ADD(mraw_alloc_overflow_if_len_0_failure);
    TEST_ADD(mraw_alloc_overflow_if_len_not_0);
    TEST_ADD(mraw_alloc_if_len_not_0);
    TEST_ADD(mraw_realloc);
    TEST_ADD(mraw_realloc_eq);
    TEST_ADD(mraw_realloc_tail_0);
    TEST_ADD(mraw_realloc_tail_0_poison);
    TEST_ADD(mraw_realloc_tail_n);
    TEST_ADD(mraw_realloc_tail_less);
    TEST_ADD(mraw_realloc_tail_great);
    TEST_ADD(mraw_realloc_n);
    TEST_ADD(mraw_realloc_n_0);
    TEST_ADD(mraw_realloc_n_less);
    TEST_ADD(mraw_realloc_n_less_keep_data);
    TEST_ADD(mraw_realloc_n_less_keep_next);
    TEST_ADD(mraw_realloc_n_great);
    TEST_ADD(mraw_calloc);
    TEST_ADD(mraw_free_last);
    TEST_ADD(mraw_free_last_not_last);
    TEST_ADD(mraw_free_last_poison);
    TEST_ADD(mraw_free);
    TEST_ADD(mraw_free_poison);
    TEST_ADD(mraw_free_closest);
    TEST_ADD(mraw_join);
    TEST_ADD(mraw_join_chunks);
    TEST_ADD(mraw_chunk_guard);
    TEST_ADD(clean);
    TEST_ADD(clean_free);
    TEST_ADD(destroy);
    TEST_ADD(destroy_stack);

    TEST_RUN("lexbor/core/mraw");
    TEST_RELEASE();
}
