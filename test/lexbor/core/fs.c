/*
 * Copyright (C) 2026 Alexander Borisov
 *
 * Author: Alexander Borisov <borisov@lexbor.com>
 */

#include <unit/test.h>

#include <lexbor/core/fs.h>


#define FS_DOT     (1u << 0)
#define FS_DOTDOT  (1u << 1)
#define FS_HIDDEN  (1u << 2)
#define FS_A       (1u << 3)
#define FS_B       (1u << 4)
#define FS_SUB     (1u << 5)
#define FS_ALL     (FS_DOT | FS_DOTDOT | FS_HIDDEN | FS_A | FS_B | FS_SUB)


typedef struct {
    size_t   count;
    size_t   stop_after;
    unsigned seen;
    bool     unknown;
    bool     repeated;
    bool     bad_path;
}
fs_ctx_t;


static const char *dir_path;
static size_t     dir_path_len;

static const char *fs_names[] = {".", "..", ".hidden", "a.txt", "b.txt", "sub"};


static lexbor_action_t
fs_callback(const lxb_char_t *fullpath, size_t fullpath_len,
            const lxb_char_t *filename, size_t filename_len, void *ctx)
{
    size_t i, len;
    fs_ctx_t *fs = ctx;

    fs->count++;

    if (fullpath_len != dir_path_len + 1 + filename_len
        || strlen((const char *) fullpath) != fullpath_len
        || strlen((const char *) filename) != filename_len
        || memcmp(fullpath, dir_path, dir_path_len) != 0
        || fullpath[dir_path_len] != '/'
        || memcmp(&fullpath[dir_path_len + 1], filename, filename_len) != 0)
    {
        fs->bad_path = true;
    }

    for (i = 0; i < sizeof(fs_names) / sizeof(fs_names[0]); i++) {
        len = strlen(fs_names[i]);

        if (len == filename_len && memcmp(fs_names[i], filename, len) == 0) {
            if (fs->seen & (1u << i)) {
                fs->repeated = true;
            }

            fs->seen |= 1u << i;

            break;
        }
    }

    if (i == sizeof(fs_names) / sizeof(fs_names[0])) {
        fs->unknown = true;
    }

    if (fs->count == fs->stop_after) {
        return LEXBOR_ACTION_STOP;
    }

    return LEXBOR_ACTION_OK;
}

static lxb_status_t
fs_read(const char *path, lexbor_fs_dir_opt_t opt, size_t stop_after,
        fs_ctx_t *fs)
{
    memset(fs, 0, sizeof(fs_ctx_t));

    fs->stop_after = stop_after;

    return lexbor_fs_dir_read((const lxb_char_t *) path, opt,
                              fs_callback, fs);
}

static char *
fs_path(const char *suffix)
{
    char *path;
    size_t len;

    len = strlen(suffix);

    path = lexbor_malloc(dir_path_len + len + 1);
    if (path == NULL) {
        return NULL;
    }

    memcpy(path, dir_path, dir_path_len);
    memcpy(&path[dir_path_len], suffix, len + 1);

    return path;
}

TEST_BEGIN(all)
{
    fs_ctx_t fs;

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_UNDEF, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_ALL);
    test_eq_size(fs.count, 6);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(trailing_slash)
{
    char *path;
    fs_ctx_t fs;
    lxb_status_t status;

    path = fs_path("/");
    test_ne(path, NULL);

    status = fs_read(path, LEXBOR_FS_DIR_OPT_UNDEF, 0, &fs);

    lexbor_free(path);

    test_eq(status, LXB_STATUS_OK);
    test_eq(fs.seen, FS_ALL);
    test_eq_size(fs.count, 6);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(without_hidden)
{
    fs_ctx_t fs;

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_HIDDEN, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_A | FS_B | FS_SUB);
    test_eq_size(fs.count, 3);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(without_dir)
{
    fs_ctx_t fs;

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_DIR, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_HIDDEN | FS_A | FS_B);
    test_eq_size(fs.count, 3);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_DIR
                    |LEXBOR_FS_DIR_OPT_WITHOUT_HIDDEN, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_A | FS_B);
    test_eq_size(fs.count, 2);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(without_file)
{
    fs_ctx_t fs;

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_FILE, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_DOT | FS_DOTDOT | FS_SUB);
    test_eq_size(fs.count, 3);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_FILE
                    |LEXBOR_FS_DIR_OPT_WITHOUT_HIDDEN, 0, &fs),
            LXB_STATUS_OK);
    test_eq(fs.seen, FS_SUB);
    test_eq_size(fs.count, 1);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.repeated, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(stop)
{
    fs_ctx_t fs;

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_UNDEF, 1, &fs),
            LXB_STATUS_OK);
    test_eq_size(fs.count, 1);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.bad_path, false);

    test_eq(fs_read(dir_path, LEXBOR_FS_DIR_OPT_WITHOUT_HIDDEN, 2, &fs),
            LXB_STATUS_OK);
    test_eq_size(fs.count, 2);
    test_eq_bool(fs.unknown, false);
    test_eq_bool(fs.bad_path, false);
}
TEST_END

TEST_BEGIN(not_directory)
{
    char *path;
    fs_ctx_t fs;
    lxb_status_t status;

    path = fs_path("/missing");
    test_ne(path, NULL);

    status = fs_read(path, LEXBOR_FS_DIR_OPT_UNDEF, 0, &fs);

    lexbor_free(path);

    test_eq(status, LXB_STATUS_ERROR);
    test_eq_size(fs.count, 0);

    path = fs_path("/a.txt");
    test_ne(path, NULL);

    status = fs_read(path, LEXBOR_FS_DIR_OPT_UNDEF, 0, &fs);

    lexbor_free(path);

    test_eq(status, LXB_STATUS_ERROR);
    test_eq_size(fs.count, 0);
}
TEST_END

int
main(int argc, const char *argv[])
{
    if (argc < 2) {
        printf("Usage:\n\tfs <directory path>\n");
        return EXIT_FAILURE;
    }

    dir_path = argv[1];
    dir_path_len = strlen(dir_path);

    TEST_INIT();

    TEST_ADD(all);
    TEST_ADD(trailing_slash);
    TEST_ADD(without_hidden);
    TEST_ADD(without_dir);
    TEST_ADD(without_file);
    TEST_ADD(stop);
    TEST_ADD(not_directory);

    TEST_RUN("lexbor/core/fs");
    TEST_RELEASE();
}
