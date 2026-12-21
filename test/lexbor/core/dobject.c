/*
 * Copyright (C) 2018 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/dobject.h>

#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    #include <sanitizer/asan_interface.h>
#endif


typedef struct {
    size_t a;
    char   b;
    int    c;
}
test_data_t;


TEST_BEGIN(init)
{
    lexbor_dobject_t *dobj = lexbor_dobject_create();
    lxb_status_t status = lexbor_dobject_init(dobj, 128, sizeof(test_data_t));

    test_eq(status, LXB_STATUS_OK);

    lexbor_dobject_destroy(dobj, true);
}
TEST_END

TEST_BEGIN(init_null)
{
    lxb_status_t status = lexbor_dobject_init(NULL, 128, sizeof(test_data_t));
    test_eq(status, LXB_STATUS_ERROR_OBJECT_IS_NULL);
}
TEST_END

TEST_BEGIN(init_stack)
{
    lexbor_dobject_t dobj;
    lxb_status_t status = lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_eq(status, LXB_STATUS_OK);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(init_args)
{
    lexbor_dobject_t dobj = {0};
    lxb_status_t status;

    status = lexbor_dobject_init(&dobj, 0, sizeof(test_data_t));
    test_eq(status, LXB_STATUS_ERROR_WRONG_ARGS);

    status = lexbor_dobject_init(&dobj, 128, 0);
    test_eq(status, LXB_STATUS_ERROR_WRONG_ARGS);

    status = lexbor_dobject_init(&dobj, 0, 0);
    test_eq(status, LXB_STATUS_ERROR_WRONG_ARGS);

    status = lexbor_dobject_init(&dobj, 1, SIZE_MAX);
    test_eq(status, LXB_STATUS_ERROR_OVERFLOW);
    test_eq(dobj.mem, NULL);

    status = lexbor_dobject_init(&dobj, (SIZE_MAX / 2) + 2, 2);
    test_eq(status, LXB_STATUS_ERROR_OVERFLOW);
    test_eq(dobj.mem, NULL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_alloc)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_data_t *data = lexbor_dobject_alloc(&dobj);

    test_ne(data, NULL);
    test_eq_size(lexbor_dobject_allocated(&dobj), 1UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_calloc)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_data_t *data = lexbor_dobject_calloc(&dobj);

    test_eq_size(data->a, 0UL);
    test_eq_char(data->b, 0x00);
    test_eq_int(data->c, 0);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_mem_chunk)
{
    size_t count = 128;

    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, count, sizeof(test_data_t));

    for (size_t i = 0; i < count; i++) {
        lexbor_dobject_alloc(&dobj);
    }

    test_eq_size(lexbor_mem_chunk_length(dobj.mem), 1UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_alloc_free_alloc)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_data_t *data = lexbor_dobject_alloc(&dobj);

    data->a = 159753UL;
    data->b = 'L';
    data->c = 12;

    lexbor_dobject_free(&dobj, data);

    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 1UL);

    data = lexbor_dobject_alloc(&dobj);

    test_eq_size(data->a, 159753UL);
    test_eq_char(data->b, 'L');
    test_eq_int(data->c, 12);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_cache)
{
    lexbor_dobject_t dobj;

    size_t data_size;
    test_data_t *data[100];

    data_size = sizeof(data) / sizeof(*data);

    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    for (size_t i = 0; i < data_size; i++) {
        data[i] = lexbor_dobject_alloc(&dobj);
        test_eq_size(lexbor_dobject_allocated(&dobj), (i + 1));
    }

    for (size_t i = 0; i < data_size; i++) {
        lexbor_dobject_free(&dobj, data[i]);
        test_eq_size(lexbor_dobject_cache_length(&dobj), (i + 1));
    }

    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 100UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(absolute_position)
{
    test_data_t *data;
    lexbor_dobject_t dobj;

    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    for (size_t i = 0; i < 100; i++) {
        data = lexbor_dobject_alloc(&dobj);

        data->a = i;
        data->b = (char) i;
        data->c = (int) i + 5;
    }

    data = lexbor_dobject_by_absolute_position(&dobj, 34);

    test_eq_size(data->a, 34UL);
    test_eq_char(data->b, (char) 34);
    test_eq_int(data->c, 39);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(absolute_position_up)
{
    test_data_t *data;
    lexbor_dobject_t dobj;

    lexbor_dobject_init(&dobj, 27, sizeof(test_data_t));

    for (size_t i = 0; i < 213; i++) {
        data = lexbor_dobject_alloc(&dobj);

        data->a = i;
        data->b = (char) i;
        data->c = (int) i + 5;
    }

    data = lexbor_dobject_by_absolute_position(&dobj, 121);

    test_eq_size(data->a, 121UL);
    test_eq_char(data->b, (char) 121);
    test_eq_int(data->c, 126);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(absolute_position_edge)
{
    test_data_t *data;
    lexbor_dobject_t dobj;

    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    for (size_t i = 0; i < 256; i++) {
        data = lexbor_dobject_alloc(&dobj);

        data->a = i;
        data->b = (char) i;
        data->c = (int) i + 5;
    }

    data = lexbor_dobject_by_absolute_position(&dobj, 128);

    test_eq_size(data->a, 128UL);
    test_eq_char(data->b, (char) 128);
    test_eq_int(data->c, 133);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(absolute_position_unaligned)
{
    size_t i;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    uint8_t *slots[37];

    status = lexbor_dobject_init(&dobj, 10, 13);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 37; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);

        memset(slots[i], (int) i, 13);
    }

    test_eq_size(dobj.mem->chunk_length, 3UL);

    for (i = 0; i < 37; i++) {
        test_eq(lexbor_dobject_by_absolute_position(&dobj, i), slots[i]);
        test_eq(slots[i][12], (uint8_t) i);
    }

    test_eq(lexbor_dobject_by_absolute_position(&dobj, 37), NULL);
    test_eq(lexbor_dobject_by_absolute_position(&dobj, 40), NULL);
    test_eq(lexbor_dobject_by_absolute_position(&dobj, SIZE_MAX), NULL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(absolute_position_freed)
{
    size_t i;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    uint8_t *data, *slots[7];

    status = lexbor_dobject_init(&dobj, 3, 100);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 7; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    test_eq_size(dobj.mem->chunk_length, 2UL);

    lexbor_dobject_free(&dobj, slots[6]);
    lexbor_dobject_free(&dobj, slots[2]);

    test_eq_size(lexbor_dobject_allocated(&dobj), 5UL);

    for (i = 0; i < 7; i++) {
        test_eq(lexbor_dobject_by_absolute_position(&dobj, i), slots[i]);
    }

    test_eq(lexbor_dobject_by_absolute_position(&dobj, 7), NULL);

    data = lexbor_dobject_alloc(&dobj);
    test_eq(data, slots[2]);

    test_eq(lexbor_dobject_by_absolute_position(&dobj, 2), slots[2]);
    test_eq(lexbor_dobject_by_absolute_position(&dobj, 7), NULL);

    lexbor_dobject_clean(&dobj);

    test_eq(lexbor_dobject_by_absolute_position(&dobj, 0), NULL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(chunk_growth)
{
    size_t i;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    lexbor_mem_chunk_t *chunk;
    void *slots[28];

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 28; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    test_eq_size(dobj.mem->chunk_length, 3UL);

    chunk = dobj.mem->chunk_first;
    test_eq_size(chunk->size, 4UL * 16UL);
    test_eq_size(chunk->length, chunk->size);

    chunk = chunk->next;
    test_eq_size(chunk->size, 8UL * 16UL);
    test_eq_size(chunk->length, chunk->size);

    chunk = chunk->next;
    test_eq_size(chunk->size, 16UL * 16UL);
    test_eq_size(chunk->length, chunk->size);
    test_eq(chunk->next, NULL);

    for (i = 0; i < 28; i++) {
        test_eq(lexbor_dobject_by_absolute_position(&dobj, i), slots[i]);
    }

    test_eq(lexbor_dobject_by_absolute_position(&dobj, 28), NULL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(chunk_growth_large)
{
    size_t i, n, total;
    void *data, *last;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    lexbor_mem_chunk_t *chunk;

    static const size_t sizes[] = {1024, 3000, 4096, 5000};

    for (n = 0; n < sizeof(sizes) / sizeof(sizes[0]); n++) {
        status = lexbor_dobject_init(&dobj, sizes[n], 8);
        test_eq(status, LXB_STATUS_OK);

        total = sizes[n] * 15;
        last = NULL;

        for (i = 0; i < total; i++) {
            data = lexbor_dobject_alloc(&dobj);
            test_ne(data, NULL);

            last = data;
        }

        test_eq_size(dobj.mem->chunk_length, 4UL);

        chunk = dobj.mem->chunk_first;

        for (i = 0; i < 4; i++) {
            test_ne(chunk, NULL);
            test_eq_size(chunk->size, (sizes[n] << i) * 8UL);
            test_eq_size(chunk->length, chunk->size);

            chunk = chunk->next;
        }

        test_eq(chunk, NULL);

        test_eq(lexbor_dobject_by_absolute_position(&dobj, total - 1), last);
        test_eq(lexbor_dobject_by_absolute_position(&dobj, total), NULL);

        lexbor_dobject_destroy(&dobj, false);
    }
}
TEST_END

TEST_BEGIN(chunk_growth_clean)
{
    size_t i;
    void *data;
    lxb_status_t status;
    lexbor_dobject_t dobj;

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 28; i++) {
        data = lexbor_dobject_alloc(&dobj);
        test_ne(data, NULL);
    }

    test_eq_size(dobj.mem->chunk_length, 3UL);

    lexbor_dobject_clean(&dobj);

    test_eq_size(dobj.mem->chunk_length, 1UL);
    test_eq_size(dobj.mem->chunk_first->size, 4UL * 16UL);

    for (i = 0; i < 5; i++) {
        data = lexbor_dobject_alloc(&dobj);
        test_ne(data, NULL);

        test_eq(lexbor_dobject_by_absolute_position(&dobj, i), data);
    }

    test_eq_size(dobj.mem->chunk_length, 2UL);
    test_eq_size(dobj.mem->chunk->size, 8UL * 16UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(chunk_poison)
{
#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    size_t i;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    uint8_t *slots[5];

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 5; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);

        test_eq_int(__asan_address_is_poisoned(slots[i]), 0);
    }

    test_eq_int(__asan_address_is_poisoned(slots[4] + 16), 1);

    lexbor_dobject_clean(&dobj);

    test_eq_int(__asan_address_is_poisoned(slots[0]), 1);

    lexbor_dobject_destroy(&dobj, false);
#endif
}
TEST_END

TEST_BEGIN(obj_rewind)
{
    size_t i;
    void *data;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    lexbor_mem_chunk_t *chunk;
    void *slots[28];

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 3; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    lexbor_dobject_free(&dobj, slots[1]);

    lexbor_dobject_rewind(&dobj);

    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 0UL);
    test_eq_size(dobj.mem->chunk_length, 1UL);
    test_eq(dobj.mem->chunk, dobj.mem->chunk_first);
    test_eq_size(dobj.mem->chunk->length, 0UL);

    for (i = 0; i < 3; i++) {
        data = lexbor_dobject_alloc(&dobj);
        test_eq(data, slots[i]);
    }

    for (i = 3; i < 28; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    test_eq_size(dobj.mem->chunk_length, 3UL);

    chunk = dobj.mem->chunk;

    lexbor_dobject_rewind(&dobj);

    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(dobj.mem->chunk_length, 1UL);
    test_eq(dobj.mem->chunk_first, chunk);
    test_eq(dobj.mem->chunk, chunk);
    test_eq(chunk->prev, NULL);
    test_eq(chunk->next, NULL);
    test_eq_size(chunk->size, 16UL * 16UL);
    test_eq_size(chunk->length, 0UL);

    for (i = 0; i < 16; i++) {
        data = lexbor_dobject_alloc(&dobj);
        test_eq(data, &chunk->data[i * 16]);
        test_eq(lexbor_dobject_by_absolute_position(&dobj, i), data);
    }

    test_eq_size(dobj.mem->chunk_length, 1UL);

    data = lexbor_dobject_alloc(&dobj);
    test_ne(data, NULL);

    test_eq_size(dobj.mem->chunk_length, 2UL);
    test_eq_size(dobj.mem->chunk->size, 32UL * 16UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_rewind_alloc)
{
    size_t i;
    void *data;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    lexbor_mem_chunk_t *chunk;
    void *slots[28];

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 3; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    lexbor_dobject_free(&dobj, slots[2]);

    data = lexbor_dobject_rewind_alloc(&dobj);
    test_eq(data, slots[0]);

    test_eq_size(lexbor_dobject_allocated(&dobj), 1UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 0UL);

    data = lexbor_dobject_alloc(&dobj);
    test_eq(data, slots[1]);

    for (i = 2; i < 28; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    test_eq_size(dobj.mem->chunk_length, 3UL);

    chunk = dobj.mem->chunk;

    data = lexbor_dobject_rewind_alloc(&dobj);
    test_eq(data, chunk->data);

    test_eq_size(lexbor_dobject_allocated(&dobj), 1UL);
    test_eq_size(dobj.mem->chunk_length, 1UL);
    test_eq(dobj.mem->chunk_first, chunk);
    test_eq_size(chunk->length, 16UL);

    data = lexbor_dobject_alloc(&dobj);
    test_eq(data, &chunk->data[16]);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(obj_rewind_poison)
{
#if defined(LEXBOR_HAVE_ADDRESS_SANITIZER)
    size_t i;
    uint8_t *data;
    lxb_status_t status;
    lexbor_dobject_t dobj;
    uint8_t *slots[5];

    status = lexbor_dobject_init(&dobj, 4, 16);
    test_eq(status, LXB_STATUS_OK);

    for (i = 0; i < 5; i++) {
        slots[i] = lexbor_dobject_alloc(&dobj);
        test_ne(slots[i], NULL);
    }

    lexbor_dobject_rewind(&dobj);

    test_eq_int(__asan_address_is_poisoned(slots[4]), 1);

    data = lexbor_dobject_rewind_alloc(&dobj);
    test_eq(data, slots[4]);

    test_eq_int(__asan_address_is_poisoned(data), 0);
    test_eq_int(__asan_address_is_poisoned(data + 15), 0);
    test_eq_int(__asan_address_is_poisoned(data + 16), 1);

    lexbor_dobject_destroy(&dobj, false);
#endif
}
TEST_END

TEST_BEGIN(obj_free)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_data_t *data = lexbor_dobject_alloc(&dobj);
    lexbor_dobject_free(&dobj, data);

    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 1UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(clean)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_data_t *data = lexbor_dobject_alloc(&dobj);
    test_ne(data, NULL);

    lexbor_dobject_clean(&dobj);
    test_eq_size(lexbor_dobject_allocated(&dobj), 0UL);
    test_eq_size(lexbor_dobject_cache_length(&dobj), 0UL);

    lexbor_dobject_destroy(&dobj, false);
}
TEST_END

TEST_BEGIN(clean_empty)
{
    lxb_status_t status;
    lexbor_dobject_t *dobj;

    dobj = lexbor_dobject_create();
    test_ne(dobj, NULL);

    lexbor_dobject_clean(dobj);
    test_eq_size(lexbor_dobject_allocated(dobj), 0UL);

    status = lexbor_dobject_init(dobj, 4, sizeof(test_data_t));
    test_eq(status, LXB_STATUS_OK);
    test_ne(lexbor_dobject_alloc(dobj), NULL);

    lexbor_dobject_destroy(dobj, false);

    lexbor_dobject_clean(dobj);
    test_eq_size(lexbor_dobject_allocated(dobj), 0UL);

    lexbor_dobject_destroy(dobj, true);
}
TEST_END

TEST_BEGIN(destroy)
{
    lexbor_dobject_t *dobj = lexbor_dobject_create();
    lexbor_dobject_init(dobj, 128, sizeof(test_data_t));

    test_eq(lexbor_dobject_destroy(dobj, true), NULL);

    dobj = lexbor_dobject_create();
    lexbor_dobject_init(dobj, 128, sizeof(test_data_t));

    test_eq(lexbor_dobject_destroy(dobj, false), dobj);
    test_eq(lexbor_dobject_destroy(dobj, true), NULL);
    test_eq(lexbor_dobject_destroy(NULL, false), NULL);
}
TEST_END

TEST_BEGIN(destroy_stack)
{
    lexbor_dobject_t dobj;
    lexbor_dobject_init(&dobj, 128, sizeof(test_data_t));

    test_eq(lexbor_dobject_destroy(&dobj, false), &dobj);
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
    TEST_ADD(clean);
    TEST_ADD(clean_empty);
    TEST_ADD(obj_alloc);
    TEST_ADD(obj_calloc);
    TEST_ADD(obj_mem_chunk);
    TEST_ADD(obj_alloc_free_alloc);
    TEST_ADD(obj_cache);
    TEST_ADD(absolute_position);
    TEST_ADD(absolute_position_up);
    TEST_ADD(absolute_position_edge);
    TEST_ADD(absolute_position_unaligned);
    TEST_ADD(absolute_position_freed);
    TEST_ADD(chunk_growth);
    TEST_ADD(chunk_growth_large);
    TEST_ADD(chunk_growth_clean);
    TEST_ADD(chunk_poison);
    TEST_ADD(obj_rewind);
    TEST_ADD(obj_rewind_alloc);
    TEST_ADD(obj_rewind_poison);
    TEST_ADD(obj_free);
    TEST_ADD(destroy);
    TEST_ADD(destroy_stack);

    TEST_RUN("lexbor/core/dobject");
    TEST_RELEASE();
}
