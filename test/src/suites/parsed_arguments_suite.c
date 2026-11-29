#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "mocks.h"
#include "parsed_arguments.h"
#include "file_stats.h"
#include <errno.h>
#include <string.h>

#define SUITE_NAME "parsed_arguments"

static t_result *parsed_arguments_result;
static t_parsed_arguments *sut;

static void test_setup(void)
{
    reset_printing_buffer();
    vfs_mock_reset();
}

static void test_teardown(void)
{
    result_destroy(&parsed_arguments_result);
    parsed_arguments_destroy(&sut);
}

static void get_parsed_arguments_result(const int argc, const char **args)
{
    parsed_arguments_result = parse_arguments(argc, args);
    sut = result_get_value(parsed_arguments_result);
}

static void should_be_created_correctly(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", "..", "."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { ".", NULL };

    get_parsed_arguments_result(1, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_PTR_NOT_NULL(sut);
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], ".");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_sort_all_operands_together_without_following_symlinks_with_d(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_FILE("file"),
        MOCK_SYMLINK("link", "dir"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "-dr", "link", "file", NULL };
    get_parsed_arguments_result(4, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_FALSE(parsed_arguments_has_directory_file_operands(sut));
    const char * const *operands = parsed_arguments_get_non_directory_file_operands(sut);
    t_file_stats * const *stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[0]);
    CU_ASSERT_STRING_EQUAL(operands[0], "link");
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[1]);
    CU_ASSERT_STRING_EQUAL(operands[1], "file");
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[2]);
    CU_ASSERT_STRING_EQUAL(operands[2], "dir");
    CU_ASSERT_PTR_NULL(operands[3]);
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[0]), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[1]), FILE_TYPE_REGULAR);
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[2]), FILE_TYPE_DIRECTORY);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_include_stats_for_the_implicit_operand_with_d(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-d", NULL };
    get_parsed_arguments_result(1, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_FALSE(parsed_arguments_has_directory_file_operands(sut));
    const char * const *operands = parsed_arguments_get_non_directory_file_operands(sut);
    t_file_stats * const *stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[0]);
    CU_ASSERT_STRING_EQUAL(operands[0], ".");
    CU_ASSERT_PTR_NULL(operands[1]);
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[0]), FILE_TYPE_DIRECTORY);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_skip_lstat_for_the_implicit_operand_without_d(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY(".", DEFAULT_DIR_MODE, NULL, NULL, ((t_vfs_mock_errors){ .lstat_errno = EACCES })),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", NULL };
    get_parsed_arguments_result(1, args);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_has_directory_file_operands(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_report_lstat_failure_for_the_implicit_operand_with_d(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY(".", DEFAULT_DIR_MODE, NULL, NULL, ((t_vfs_mock_errors){ .lstat_errno = EACCES })),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-d", NULL };
    get_parsed_arguments_result(1, args);

    CU_ASSERT_TRUE(result_has_failed(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL_FATAL(sut);
    CU_ASSERT_FALSE(parsed_arguments_has_directory_file_operands(sut));
    CU_ASSERT_PTR_NULL(parsed_arguments_get_non_directory_file_operands(sut)[0]);
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '.': %s\n", strerror(EACCES)));
}

static void should_report_a_missing_lone_dash_operand(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-", NULL };
    get_parsed_arguments_result(1, args);

    CU_ASSERT_TRUE(result_has_failed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_is_file_operand(sut, "-"));
    CU_ASSERT_FALSE(parsed_arguments_has_directory_file_operands(sut));
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '-': %s\n", strerror(ENOENT)));
}

static void should_keep_an_existing_lone_dash_as_a_file_operand(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("-"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "-", NULL };
    get_parsed_arguments_result(2, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    const char * const *operands = parsed_arguments_get_non_directory_file_operands(sut);
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[0]);
    CU_ASSERT_STRING_EQUAL(operands[0], "-");
    CU_ASSERT_PTR_NULL(operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_be_destroyed_correctly(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", "..", "."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { NULL };
    get_parsed_arguments_result(0, valid_args);

    parsed_arguments_destroy(&sut);

    CU_ASSERT_PTR_NULL(sut);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_not_fail_to_destroy_when_a_null_pointer_is_passed(void)
{
    parsed_arguments_destroy(NULL);

    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_not_fail_to_destroy_if_its_already_null(void)
{
    t_parsed_arguments *invalid = NULL;

    parsed_arguments_destroy(&invalid);

    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_if_num_of_arguments_is_negative(void)
{
    const char *args[] = { "valid", "args", NULL };
    get_parsed_arguments_result(-1, args);

    CU_ASSERT_PTR_NULL(sut);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_if_arguments_are_NULL(void)
{
    get_parsed_arguments_result(1, NULL);

    CU_ASSERT_PTR_NULL(sut);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_default_values_if_arguments_are_NULL(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", "..", "."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { NULL };

    get_parsed_arguments_result(0, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_PTR_NOT_NULL(sut);
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], ".");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_non_directory_file_operands_if_NULL_parsed_arguments_are_passed(void)
{
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(NULL);

    CU_ASSERT_PTR_NULL(non_directory_file_operands);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_the_non_directory_file_operands(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SOCKET("1_socket"),
        MOCK_SYMLINK("2_symlink", "4_reg_file"),
        MOCK_CHAR_DEVICE("3_char_device"),
        MOCK_FILE("4_reg_file"),
        MOCK_FIFO("5_pipe"),
        MOCK_DIR("6_dir", ".", ".."),
        MOCK_BLOCK_DEVICE("7_block_device"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "1_socket", "2_symlink", "3_char_device", "4_reg_file", "5_pipe", "6_dir", "7_block_device", NULL };
    get_parsed_arguments_result(7, args);

    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);

    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], args[0]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], args[1]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[2], args[2]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[3], args[3]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[4], args[4]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[5], args[6]);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[6]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_classify_a_symlink_to_a_directory_as_non_directory_with_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK("link", "dir"),
        MOCK_DIR("dir", ".", "..", "inside"),
        MOCK_FILE("dir/inside"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "link", NULL };
    get_parsed_arguments_result(2, args);

    const char * const *non_directory_operands = parsed_arguments_get_non_directory_file_operands(sut);
    t_file_stats * const *non_directory_stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    const char * const *directory_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_STRING_EQUAL(non_directory_operands[0], "link");
    CU_ASSERT_EQUAL(file_stats_get_file_type(non_directory_stats[0]), FILE_TYPE_SYMLINK);
    CU_ASSERT_PTR_NULL(directory_operands[0]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_follow_a_symlink_to_a_directory_without_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK("link", "dir"),
        MOCK_DIR("dir", ".", "..", "inside"),
        MOCK_FILE("dir/inside"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "link", NULL };
    get_parsed_arguments_result(1, args);

    const char * const *non_directory_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_PTR_NULL(non_directory_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_operands[0], "link");
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_follow_a_directory_symlink_when_columns_override_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK("link", "dir"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-lC", "link", NULL };
    get_parsed_arguments_result(2, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    const char * const *directories = parsed_arguments_get_directory_file_operands(sut);
    CU_ASSERT_PTR_NOT_NULL_FATAL(directories[0]);
    CU_ASSERT_STRING_EQUAL(directories[0], "link");
    CU_ASSERT_PTR_NULL(directories[1]);
    CU_ASSERT_PTR_NULL(parsed_arguments_get_non_directory_file_operands(sut)[0]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_keep_link_metadata_when_immediate_directories_override_recursion(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY("link", DEFAULT_SYMLINK_MODE, NULL, "dir", ((t_vfs_mock_errors){ .stat_errno = EACCES })),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-dRC", "link", "dir", NULL };
    get_parsed_arguments_result(3, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    const char * const *operands = parsed_arguments_get_non_directory_file_operands(sut);
    t_file_stats * const *stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[0]);
    CU_ASSERT_STRING_EQUAL(operands[0], "dir");
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[0]), FILE_TYPE_DIRECTORY);
    CU_ASSERT_PTR_NOT_NULL_FATAL(operands[1]);
    CU_ASSERT_STRING_EQUAL(operands[1], "link");
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[1]), FILE_TYPE_SYMLINK);
    CU_ASSERT_PTR_NULL(operands[2]);
    CU_ASSERT_PTR_NULL(parsed_arguments_get_directory_file_operands(sut)[0]);
    CU_ASSERT_FALSE(parsed_arguments_should_recurse(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_stats_if_NULL_parsed_arguments_are_passed(void)
{
    CU_ASSERT_PTR_NULL(parsed_arguments_get_non_directory_file_operands_stats(NULL));
}

static void should_return_combined_operand_stats_in_argument_order(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("z_file"),
        MOCK_FILE("a_file"),
        MOCK_DIR_DEFAULT_ACL("directory"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "z_file", "missing", "directory", "a_file", NULL };
    get_parsed_arguments_result(5, args);

    int count = 0;
    t_file_stats * const *stats = parsed_arguments_get_file_operands_stats(sut, &count);
    t_file_stats * const *sorted_files = parsed_arguments_get_non_directory_file_operands_stats(sut);

    CU_ASSERT_TRUE(result_has_failed(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL_FATAL(stats);
    CU_ASSERT_EQUAL_FATAL(count, 4);
    CU_ASSERT_PTR_EQUAL(stats[0], sorted_files[1]);
    CU_ASSERT_PTR_NULL(stats[1]);
    CU_ASSERT_EQUAL(file_stats_get_file_type(stats[2]), FILE_TYPE_DIRECTORY);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(stats[2]), FILE_ACL_REAL);
    CU_ASSERT_PTR_EQUAL(stats[3], sorted_files[0]);
}

static void should_return_stats_for_non_directory_file_operands_in_sorted_order(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SOCKET("z_socket"),
        MOCK_DIR("directory", ".", ".."),
        MOCK_FILE("a_file"),
        MOCK_FIFO("m_fifo"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "z_socket", "directory", "a_file", "m_fifo", NULL };
    get_parsed_arguments_result(4, args);

    t_file_stats * const *non_directory_stats = parsed_arguments_get_non_directory_file_operands_stats(sut);

    CU_ASSERT_PTR_NOT_NULL(non_directory_stats);
    CU_ASSERT_EQUAL(file_stats_get_file_type(non_directory_stats[0]), FILE_TYPE_REGULAR);
    CU_ASSERT_EQUAL(file_stats_get_file_type(non_directory_stats[1]), FILE_TYPE_FIFO);
    CU_ASSERT_EQUAL(file_stats_get_file_type(non_directory_stats[2]), FILE_TYPE_SOCKET);
    CU_ASSERT_PTR_NULL(non_directory_stats[3]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_directory_file_operands_if_NULL_parsed_arguments_are_passed(void)
{
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(NULL);

    CU_ASSERT_PTR_NULL(directory_file_operands);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_the_directory_file_operands(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SOCKET("socket"),
        MOCK_SYMLINK("symlink", "reg_file"),
        MOCK_DIR("dir1", ".", ".."),
        MOCK_CHAR_DEVICE("char_device"),
        MOCK_FILE("reg_file"),
        MOCK_FIFO("pipe"),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_BLOCK_DEVICE("block_device"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "socket", "symlink", "dir1", "char_device", "reg_file", "pipe", "dir2", "block_device", NULL };
    get_parsed_arguments_result(8, args);

    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], args[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], args[6]);
    CU_ASSERT_PTR_NULL(directory_file_operands[2]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_multiple_file_operands_if_NULL_parsed_arguments_are_passed(void)
{
    const int has_multiple_file_operands = parsed_arguments_has_multiple_file_operands(NULL);

    CU_ASSERT_FALSE(has_multiple_file_operands);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_multiple_file_operands_if_has_less_than_two(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { NULL };
    get_parsed_arguments_result(0, args);

    const int has_multiple_file_operands = parsed_arguments_has_multiple_file_operands(sut);

    CU_ASSERT_FALSE(has_multiple_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_multiple_file_operands_if_has_equal_or_more_than_two(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "dir", NULL };
    get_parsed_arguments_result(2, args);

    const int has_multiple_file_operands = parsed_arguments_has_multiple_file_operands(sut);

    CU_ASSERT_TRUE(has_multiple_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_has_directory_file_operands_if_NULL_parsed_arguments_are_passed(void)
{
    const int has_directory_file_operands = parsed_arguments_has_directory_file_operands(NULL);

    CU_ASSERT_FALSE(has_directory_file_operands);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_has_directory_file_operands_if_it_does_not_have_any(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_FILE("file3"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "file2", "file3", NULL };
    get_parsed_arguments_result(3, args);

    const int has_directory_file_operands = parsed_arguments_has_directory_file_operands(sut);

    CU_ASSERT_FALSE(has_directory_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_has_directory_file_operands_if_it_has_at_least_one(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", NULL };
    get_parsed_arguments_result(1, args);

    const int has_directory_file_operands = parsed_arguments_has_directory_file_operands(sut);

    CU_ASSERT_TRUE(has_directory_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_has_mixed_types_file_operands_if_it_null_parsed_arguments_are_specified(void)
{
    CU_ASSERT_FALSE(parsed_arguments_has_mixed_types_file_operands(NULL));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_has_mixed_types_file_operands_if_it_does_not_have_at_least_one_non_dir_and_one_dir(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file2", "file", NULL };
    get_parsed_arguments_result(2, args);

    const int has_mixed_types_file_operands = parsed_arguments_has_mixed_types_file_operands(sut);

    CU_ASSERT_FALSE(has_mixed_types_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_has_mixed_types_file_operands_if_it_does_have_at_least_one_non_dir_and_one_dir(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "file", NULL };
    get_parsed_arguments_result(2, args);

    const int has_mixed_types_file_operands = parsed_arguments_has_mixed_types_file_operands(sut);

    CU_ASSERT_TRUE(has_mixed_types_file_operands);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_sort_the_non_directory_file_operands_by_ascii_by_default(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("a"),
        MOCK_FILE("2file"),
        MOCK_FILE("_Reg"),
        MOCK_FILE("f"),
        MOCK_FILE(".hidden_file"),
        MOCK_FILE("FILE"),
        MOCK_DIR("_DIR", "~file", ".", "file1", "..", "-file"),
        MOCK_DIR(".hiddir", "file2", "..", "FILE", ".", "symlink"),
        MOCK_DIR("dir", "..", "2FILE", ".", "file3"),
        MOCK_FILE("_DIR/~file"),
        MOCK_FILE("_DIR/file1"),
        MOCK_FILE("_DIR/-file"),
        MOCK_FILE(".hiddir/file2"),
        MOCK_FILE(".hiddir/FILE"),
        MOCK_SYMLINK(".hiddir/symlink", ".hiddir/FILE"),
        MOCK_FILE("dir/2FILE"),
        MOCK_FILE("dir/file3"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "a", "2file", "_DIR", ".hiddir", "_Reg", "f", "dir", ".hidden_file", "FILE", NULL };
    get_parsed_arguments_result(9, args);

    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);

    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], args[7]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], args[1]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[2], args[8]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[3], args[4]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[4], args[0]);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[5], args[5]);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[6]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_sort_the_directory_file_operands_by_ascii_by_default(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("a"),
        MOCK_FILE("2file"),
        MOCK_FILE("_Reg"),
        MOCK_FILE("f"),
        MOCK_FILE(".hidden_file"),
        MOCK_FILE("FILE"),
        MOCK_DIR("_DIR", "~file", ".", "file1", "..", "-file"),
        MOCK_DIR(".hiddir", "file2", "..", "FILE", ".", "symlink"),
        MOCK_DIR("dir", "..", "2FILE", ".", "file3"),
        MOCK_FILE("_DIR/~file"),
        MOCK_FILE("_DIR/file1"),
        MOCK_FILE("_DIR/-file"),
        MOCK_FILE(".hiddir/file2"),
        MOCK_FILE(".hiddir/FILE"),
        MOCK_SYMLINK(".hiddir/symlink", ".hiddir/FILE"),
        MOCK_FILE("dir/2FILE"),
        MOCK_FILE("dir/file3"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "a", "2file", "_DIR", ".hiddir", "_Reg", "f", "dir", ".hidden_file", "FILE", NULL };
    get_parsed_arguments_result(9, args);

    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], args[3]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], args[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[2], args[6]);
    CU_ASSERT_PTR_NULL(directory_file_operands[3]);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_option_and_file_operands_if_the_option_was_the_first_specified_argument(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-R", "file", "file2", "dir", NULL };

    get_parsed_arguments_result(4, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_recurse(sut));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "file2");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_sort_file_operands_by_modification_time_with_ascii_name_ties_when_t_option_is_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("old", MOCK_MODIFICATION_TIME(1, 1, 2020, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("same_z", MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("same_a", MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("new", MOCK_MODIFICATION_TIME(1, 1, 2025, 0, 0, 0)),
        MOCK_DIR_WITH_STATS("dir_old", NULL, MOCK_MODIFICATION_TIME(1, 1, 2020, 0, 0, 0)),
        MOCK_DIR_WITH_STATS("dir_same_z", NULL, MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_DIR_WITH_STATS("dir_same_a", NULL, MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_DIR_WITH_STATS("dir_new", NULL, MOCK_MODIFICATION_TIME(1, 1, 2025, 0, 0, 0)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-t", "old", "same_z", "same_a", "new", "dir_old", "dir_same_z", "dir_same_a", "dir_new", NULL };
    get_parsed_arguments_result(9, args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    t_file_stats * const *non_directory_file_operands_stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "new");
    CU_ASSERT_EQUAL(file_stats_get_modification_date(non_directory_file_operands_stats[0]).timestamp,
        vfs_mock_make_timestamp(1, 1, 2025, 0, 0, 0));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "same_a");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[2], "same_z");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[3], "old");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[4]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir_new");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], "dir_same_a");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[2], "dir_same_z");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[3], "dir_old");
    CU_ASSERT_PTR_NULL(directory_file_operands[4]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_reverse_modification_time_sorting_when_r_option_is_also_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("old", MOCK_MODIFICATION_TIME(1, 1, 2020, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("same_z", MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("same_a", MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("new", MOCK_MODIFICATION_TIME(1, 1, 2025, 0, 0, 0)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-t", "-r", "old", "same_z", "same_a", "new", NULL };
    get_parsed_arguments_result(6, args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "old");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "same_z");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[2], "same_a");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[3], "new");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[4]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_option_and_file_operands_if_the_option_was_a_middle_specified_argument(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "file", "file2", "-R", "dir", NULL };

    get_parsed_arguments_result(4, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_recurse(sut));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "file2");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_option_and_file_operands_if_the_option_was_the_last_specified_argument(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "file", "file2", "dir", "-R", NULL };

    get_parsed_arguments_result(4, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_recurse(sut));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "file2");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_recursive_option(void)
{
    const char *arguments[] = { "-R", NULL };

    get_parsed_arguments_result(1, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_recurse(sut));
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], ".");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_a_option(void)
{
    const char *arguments[] = { "-a", NULL };

    get_parsed_arguments_result(1, arguments);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(!parsed_arguments_should_filter_hidden_files(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_multiple_options_in_one_argument(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-al", "file", NULL };

    get_parsed_arguments_result(2, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(!parsed_arguments_should_filter_hidden_files(sut));
    CU_ASSERT_TRUE(parsed_arguments_get_format(sut) == FORMAT_LONG);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_r_option(void)
{
    const char *arguments[] = { "-r", NULL };

    get_parsed_arguments_result(1, arguments);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_reverse_sort(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_t_option(void)
{
    const char *arguments[] = { "-t", NULL };

    get_parsed_arguments_result(1, arguments);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_get_sort_type(sut) == SORT_TIME);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_sort_file_operands_in_reverse_order_when_r_option_is_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("alpha"),
        MOCK_FILE("zeta"),
        MOCK_DIR("dirA", ".", ".."),
        MOCK_DIR("dirB", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-r", "zeta", "dirB", "alpha", "dirA", NULL };
    get_parsed_arguments_result(5, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "zeta");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "alpha");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dirB");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], "dirA");
    CU_ASSERT_PTR_NULL(directory_file_operands[2]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_parse_the_long_format_option(void)
{
    const char *arguments[] = { "-l", NULL };

    get_parsed_arguments_result(1, arguments);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_get_format(sut) == FORMAT_LONG);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], ".");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_long_format_if_the_option_is_active(void)
{
    const char *arguments[] = { "-l", NULL };
    get_parsed_arguments_result(1, arguments);

    CU_ASSERT_TRUE(parsed_arguments_get_format(sut) == FORMAT_LONG);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_long_format_if_the_option_is_not_active(void)
{
    const char *arguments[] = { "-R", NULL };
    get_parsed_arguments_result(1, arguments);

    CU_ASSERT_FALSE(parsed_arguments_get_format(sut) == FORMAT_LONG);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_stdout_terminal_if_stdout_is_a_terminal(void)
{
    const char *arguments[] = { NULL };
    MOCK_STDOUT_IS_TTY();

    get_parsed_arguments_result(0, arguments);

    CU_ASSERT_TRUE(parsed_arguments_is_stdout_a_tty(sut));
    CU_ASSERT_EQUAL(parsed_arguments_get_format(sut), FORMAT_COLUMNS);
}

static void should_return_false_for_stdout_terminal_if_stdout_is_not_a_terminal(void)
{
    const char *arguments[] = { NULL };
    MOCK_STDOUT_IS_NOT_TTY();

    get_parsed_arguments_result(0, arguments);

    CU_ASSERT_FALSE(parsed_arguments_is_stdout_a_tty(sut));
    CU_ASSERT_EQUAL(parsed_arguments_get_format(sut), FORMAT_SINGLE_COLUMN);
}

static void should_return_false_for_stdout_terminal_if_NULL_parsed_arguments_are_passed(void)
{
    CU_ASSERT_FALSE(parsed_arguments_is_stdout_a_tty(NULL));
}

static void should_not_retrieve_advanced_stats_without_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("target"),
        MOCK_READ_SYM_LINK_ERROR(EINVAL, "link", "target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "link", NULL };
    get_parsed_arguments_result(1, arguments);

    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_retrieve_advanced_stats_with_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("target"),
        MOCK_READ_SYM_LINK_ERROR(EINVAL, "link", "target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-l", "link", NULL };
    get_parsed_arguments_result(2, arguments);

    CU_ASSERT(verify_that_the_error_printed_is("ft_ls: cannot read symbolic link '%s': %s\n", "link", strerror(EINVAL)));
}

static void should_return_default_settings_if_NULL_parsed_arguments_are_passed(void)
{
    CU_ASSERT_EQUAL(parsed_arguments_get_format(NULL), FORMAT_SINGLE_COLUMN);
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(NULL), SORT_NAME);
    CU_ASSERT_EQUAL(parsed_arguments_get_time_type(NULL), TIME_MTIME);
    CU_ASSERT_TRUE(parsed_arguments_should_print_owner(NULL));
    CU_ASSERT_FALSE(parsed_arguments_should_reverse_sort(NULL));
    CU_ASSERT_TRUE(parsed_arguments_should_filter_hidden_files(NULL));
    CU_ASSERT_FALSE(parsed_arguments_should_recurse(NULL));
    CU_ASSERT_FALSE(parsed_arguments_should_color_files(NULL));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_keep_default_format_and_filtering_when_no_options_are_specified(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "dir", NULL };
    get_parsed_arguments_result(2, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_EQUAL(parsed_arguments_get_format(sut), FORMAT_SINGLE_COLUMN);
    CU_ASSERT_TRUE(parsed_arguments_should_filter_hidden_files(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_enable_recursion_when_R_is_specified_without_operands(void)
{
    const char *args[] = { "-R", NULL };
    get_parsed_arguments_result(1, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_TRUE(parsed_arguments_should_recurse(sut));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_has_option_if_the_specified_option_was_NOT_parsed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "-l", NULL };
    get_parsed_arguments_result(2, args);

    const int has_option = parsed_arguments_should_recurse(sut);

    CU_ASSERT_FALSE(has_option);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_has_option_if_the_specified_option_was_parsed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "-R", NULL };
    get_parsed_arguments_result(2, args);

    const int has_option = parsed_arguments_should_recurse(sut);

    CU_ASSERT_TRUE(has_option);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_is_file_operand_if_NULL_parsed_arguments_are_specified(void)
{
    CU_ASSERT_FALSE(parsed_arguments_is_file_operand(NULL, "file"));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_is_file_operand_if_invalid_file_is_specified(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { NULL };
    get_parsed_arguments_result(0, args);

    CU_ASSERT_FALSE(parsed_arguments_is_file_operand(sut, NULL));
    CU_ASSERT_FALSE(parsed_arguments_is_file_operand(sut, ""));
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_false_for_is_file_operand_if_the_specified_file_was_not_passed_as_an_operand(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_DIR("directory", ".", "..", "inside"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "directory", NULL };
    get_parsed_arguments_result(2, args);

    CU_ASSERT_FALSE(parsed_arguments_is_file_operand(sut, "notPassed"));
    CU_ASSERT_FALSE(parsed_arguments_is_file_operand(sut, "directory/inside"));
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_true_for_is_file_operand_if_the_specified_file_was_passed_as_an_operand(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_DIR("directory", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "directory", NULL };
    get_parsed_arguments_result(2, args);

    CU_ASSERT_TRUE(parsed_arguments_is_file_operand(sut, "file"));
    CU_ASSERT_TRUE(parsed_arguments_is_file_operand(sut, "directory"));
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_be_created_correctly_even_if_current_directory_is_invalid_if_no_parameters_were_specified(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR_ACCESS_ERROR(EACCES, ".", "..", ".", "file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { NULL };

    get_parsed_arguments_result(0, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_PTR_NOT_NULL(sut);
    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], ".");
    CU_ASSERT_PTR_NULL(directory_file_operands[1]);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_be_created_correctly_even_if_current_directory_is_invalid_and_was_specified(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR_ACCESS_ERROR(EACCES, ".", "..", ".", "file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { ".", NULL };

    get_parsed_arguments_result(1, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT_PTR_NOT_NULL(sut);
    CU_ASSERT_TRUE(result_has_failed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_PTR_NULL(directory_file_operands[0]);
    CU_ASSERT(verify_that_the_error_printed_is("ft_ls: cannot access '%s': %s\n", valid_args[0], strerror(EACCES)));
}

static void should_be_created_correctly_even_if_the_specified_argument_cannot_be_accessed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(ENOENT, "notExistent"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { "notExistent", NULL };

    get_parsed_arguments_result(1, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n",
        "notExistent", strerror(ENOENT)
    ));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_PTR_NULL(directory_file_operands[0]);
    CU_ASSERT_FALSE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL(sut);
}

static void should_be_created_correctly_even_if_one_argument_cannot_be_accessed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(ENOENT, "notExistent"),
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { "notExistent", "file", NULL };

    get_parsed_arguments_result(2, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n",
        "notExistent", strerror(ENOENT)
    ));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[1]);
    CU_ASSERT_PTR_NULL(directory_file_operands[0]);
    CU_ASSERT_FALSE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL(sut);
}

static void should_be_created_correctly_even_if_one_argument_cannot_be_accessed_with_multiple_mixed_file_operands(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(ELOOP, "linkloop"),
        MOCK_FILE("file"),
        MOCK_SYMLINK("filelink", "file"),
        MOCK_SYMLINK("dirlink", "dir1"),
        MOCK_DIR("dir1", ".", "..", "file", "file2"),
        MOCK_DIR("empty", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { "file", "empty", "linkloop", "filelink", "dir1", "dirlink", NULL };

    get_parsed_arguments_result(6, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n",
        "linkloop", strerror(ELOOP)
    ));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "filelink");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir1");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], "dirlink");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[2], "empty");
    CU_ASSERT_PTR_NULL(directory_file_operands[3]);
    CU_ASSERT_FALSE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL(sut);
}

static void should_be_created_correctly_even_if_the_specified_arguments_cannot_be_accessed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(ENOENT, "notExistent"),
        MOCK_FILE_ACCESS_ERROR(ENOTDIR, "notADir/"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { "notExistent", "notADir/", NULL };

    get_parsed_arguments_result(2, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n",
        "notExistent", strerror(ENOENT),
        "notADir/", strerror(ENOTDIR)
    ));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_PTR_NULL(non_directory_file_operands[0]);
    CU_ASSERT_PTR_NULL(directory_file_operands[0]);
    CU_ASSERT_FALSE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL(sut);
}

static void should_be_created_correctly_even_if_some_arguments_cannot_be_accessed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(EACCES, "noPerms"),
        MOCK_FILE_ACCESS_ERROR(EFAULT, "badAddress"),
        MOCK_FILE_ACCESS_ERROR(ENOMEM, "noMem"),
        MOCK_FILE("file"),
        MOCK_SYMLINK("filelink", "file"),
        MOCK_SYMLINK("dirlink", "dir1"),
        MOCK_DIR("dir1", ".", "..", "file", "file2"),
        MOCK_DIR("empty", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *valid_args[] = { "noPerms", "file", "empty", "filelink", "dir1", "badAddress", "dirlink", "noMem", NULL };

    get_parsed_arguments_result(8, valid_args);
    const char * const *non_directory_file_operands = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directory_file_operands = parsed_arguments_get_directory_file_operands(sut);

    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n",
        "noPerms", strerror(EACCES),
        "badAddress", strerror(EFAULT),
        "noMem", strerror(ENOMEM)
    ));
    CU_ASSERT_EQUAL(parsed_arguments_get_sort_type(sut), SORT_NAME);
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[0], "file");
    CU_ASSERT_STRING_EQUAL(non_directory_file_operands[1], "filelink");
    CU_ASSERT_PTR_NULL(non_directory_file_operands[2]);
    CU_ASSERT_STRING_EQUAL(directory_file_operands[0], "dir1");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[1], "dirlink");
    CU_ASSERT_STRING_EQUAL(directory_file_operands[2], "empty");
    CU_ASSERT_PTR_NULL(directory_file_operands[3]);
    CU_ASSERT_FALSE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_PTR_NULL(result_get_error_context(parsed_arguments_result));
    CU_ASSERT_PTR_NOT_NULL(sut);
}

static void should_preserve_each_operand_group_order_when_U_option_is_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("m", MOCK_MODIFICATION_TIME(1, 1, 2024, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("z", MOCK_MODIFICATION_TIME(1, 1, 2025, 0, 0, 0)),
        MOCK_FILE_WITH_STATS("a", MOCK_MODIFICATION_TIME(1, 1, 2020, 0, 0, 0)),
        MOCK_DIR("dir_m", NULL),
        MOCK_DIR("dir_z", NULL),
        MOCK_DIR("dir_a", NULL),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-trU", "dir_m", "m", "dir_z", "z", "dir_a", "a", NULL };
    get_parsed_arguments_result(7, args);
    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));

    const char * const *files = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directories = parsed_arguments_get_directory_file_operands(sut);
    t_file_stats * const *stats = parsed_arguments_get_non_directory_file_operands_stats(sut);

    CU_ASSERT_STRING_EQUAL(files[0], "m");
    CU_ASSERT_STRING_EQUAL(files[1], "z");
    CU_ASSERT_STRING_EQUAL(files[2], "a");
    CU_ASSERT_PTR_NULL(files[3]);
    CU_ASSERT_STRING_EQUAL(directories[0], "dir_m");
    CU_ASSERT_STRING_EQUAL(directories[1], "dir_z");
    CU_ASSERT_STRING_EQUAL(directories[2], "dir_a");
    CU_ASSERT_PTR_NULL(directories[3]);
    CU_ASSERT_EQUAL(file_stats_get_modification_date(stats[0]).timestamp,
        vfs_mock_make_timestamp(1, 1, 2024, 0, 0, 0));
    CU_ASSERT_EQUAL(file_stats_get_modification_date(stats[1]).timestamp,
        vfs_mock_make_timestamp(1, 1, 2025, 0, 0, 0));
    CU_ASSERT_EQUAL(file_stats_get_modification_date(stats[2]).timestamp,
        vfs_mock_make_timestamp(1, 1, 2020, 0, 0, 0));
}

static void should_sort_file_and_directory_operands_by_access_time_with_ut(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("a", .stats.st_atim = { 100, 1 }, .stats.st_mtim = { 300, 0 }),
        MOCK_FILE_WITH_STATS("b", .stats.st_atim = { 100, 2 }, .stats.st_mtim = { 200, 0 }),
        MOCK_DIR_WITH_STATS("dir_a", NULL, .stats.st_atim = { 100, 1 }, .stats.st_mtim = { 300, 0 }),
        MOCK_DIR_WITH_STATS("dir_b", NULL, .stats.st_atim = { 100, 2 }, .stats.st_mtim = { 200, 0 }),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-ut", "a", "dir_a", "b", "dir_b", NULL };
    get_parsed_arguments_result(5, args);

    CU_ASSERT_TRUE_FATAL(result_has_succeed(parsed_arguments_result));
    const char * const *files = parsed_arguments_get_non_directory_file_operands(sut);
    const char * const *directories = parsed_arguments_get_directory_file_operands(sut);
    t_file_stats * const *stats = parsed_arguments_get_non_directory_file_operands_stats(sut);
    CU_ASSERT_STRING_EQUAL(files[0], "b");
    CU_ASSERT_STRING_EQUAL(files[1], "a");
    CU_ASSERT_PTR_NULL(files[2]);
    CU_ASSERT_STRING_EQUAL(directories[0], "dir_b");
    CU_ASSERT_STRING_EQUAL(directories[1], "dir_a");
    CU_ASSERT_PTR_NULL(directories[2]);
    CU_ASSERT_EQUAL(file_stats_get_access_date(stats[0]).nanoseconds, 2);
    CU_ASSERT_EQUAL(file_stats_get_access_date(stats[1]).nanoseconds, 1);
    CU_ASSERT(verify_that_no_error_was_printed());
}

void register_parsed_arguments_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, test_setup, test_teardown);

    if (suite != NULL)
    {
        CU_add_test(suite, "should_sort_file_and_directory_operands_by_access_time_with_ut", should_sort_file_and_directory_operands_by_access_time_with_ut);
        CU_add_test(suite, "should_preserve_each_operand_group_order_when_U_option_is_active", should_preserve_each_operand_group_order_when_U_option_is_active);
        CU_add_test(suite, "should_be_created_correctly", should_be_created_correctly);
        CU_add_test(suite, "should_report_a_missing_lone_dash_operand", should_report_a_missing_lone_dash_operand);
        CU_add_test(suite, "should_keep_an_existing_lone_dash_as_a_file_operand", should_keep_an_existing_lone_dash_as_a_file_operand);
        CU_add_test(suite, "should_sort_all_operands_together_without_following_symlinks_with_d", should_sort_all_operands_together_without_following_symlinks_with_d);
        CU_add_test(suite, "should_include_stats_for_the_implicit_operand_with_d", should_include_stats_for_the_implicit_operand_with_d);
        CU_add_test(suite, "should_skip_lstat_for_the_implicit_operand_without_d", should_skip_lstat_for_the_implicit_operand_without_d);
        CU_add_test(suite, "should_report_lstat_failure_for_the_implicit_operand_with_d", should_report_lstat_failure_for_the_implicit_operand_with_d);
        CU_add_test(suite, "should_be_destroyed_correctly", should_be_destroyed_correctly);
        CU_add_test(suite, "should_not_fail_to_destroy_when_a_null_pointer_is_passed", should_not_fail_to_destroy_when_a_null_pointer_is_passed);
        CU_add_test(suite, "should_not_fail_to_destroy_if_its_already_null", should_not_fail_to_destroy_if_its_already_null);
        CU_add_test(suite, "should_return_NULL_if_num_of_arguments_is_negative", should_return_NULL_if_num_of_arguments_is_negative);
        CU_add_test(suite, "should_return_NULL_if_arguments_are_NULL", should_return_NULL_if_arguments_are_NULL);
        CU_add_test(suite, "should_be_created_with_default_values_if_arguments_are_NULL", should_return_default_values_if_arguments_are_NULL);
        CU_add_test(suite, "should_return_NULL_non_directory_file_operands_if_NULL_parsed_arguments_are_passed", should_return_NULL_non_directory_file_operands_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_return_the_non_directory_file_operands", should_return_the_non_directory_file_operands);
        CU_add_test(suite, "should_classify_a_symlink_to_a_directory_as_non_directory_with_long_format", should_classify_a_symlink_to_a_directory_as_non_directory_with_long_format);
        CU_add_test(suite, "should_follow_a_symlink_to_a_directory_without_long_format", should_follow_a_symlink_to_a_directory_without_long_format);
        CU_add_test(suite, "should_follow_a_directory_symlink_when_columns_override_long_format", should_follow_a_directory_symlink_when_columns_override_long_format);
        CU_add_test(suite, "should_keep_link_metadata_when_immediate_directories_override_recursion", should_keep_link_metadata_when_immediate_directories_override_recursion);
        CU_add_test(suite, "should_return_NULL_stats_if_NULL_parsed_arguments_are_passed", should_return_NULL_stats_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_return_combined_operand_stats_in_argument_order", should_return_combined_operand_stats_in_argument_order);
        CU_add_test(suite, "should_return_stats_for_non_directory_file_operands_in_sorted_order", should_return_stats_for_non_directory_file_operands_in_sorted_order);
        CU_add_test(suite, "should_return_NULL_directory_file_operands_if_NULL_parsed_arguments_are_passed", should_return_NULL_directory_file_operands_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_return_the_directory_file_operands", should_return_the_directory_file_operands);
        CU_add_test(suite, "should_return_false_for_multiple_file_operands_if_NULL_parsed_arguments_are_passed", should_return_false_for_multiple_file_operands_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_return_false_for_multiple_file_operands_if_has_less_than_two", should_return_false_for_multiple_file_operands_if_has_less_than_two);
        CU_add_test(suite, "should_return_true_for_multiple_file_operands_if_has_equal_or_more_than_two", should_return_true_for_multiple_file_operands_if_has_equal_or_more_than_two);
        CU_add_test(suite, "should_return_false_for_has_directory_file_operands_if_NULL_parsed_arguments_are_passed", should_return_false_for_has_directory_file_operands_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_return_false_for_has_directory_file_operands_if_it_does_not_have_any", should_return_false_for_has_directory_file_operands_if_it_does_not_have_any);
        CU_add_test(suite, "should_return_true_for_has_directory_file_operands_if_it_has_at_least_one", should_return_true_for_has_directory_file_operands_if_it_has_at_least_one);
        CU_add_test(suite, "should_return_false_for_has_mixed_types_file_operands_if_it_null_parsed_arguments_are_specified", should_return_false_for_has_mixed_types_file_operands_if_it_null_parsed_arguments_are_specified);
        CU_add_test(suite, "should_return_false_for_has_mixed_types_file_operands_if_it_does_not_have_at_least_one_non_dir_and_one_dir", should_return_false_for_has_mixed_types_file_operands_if_it_does_not_have_at_least_one_non_dir_and_one_dir);
        CU_add_test(suite, "should_return_true_for_has_mixed_types_file_operands_if_it_does_have_at_least_one_non_dir_and_one_dir", should_return_true_for_has_mixed_types_file_operands_if_it_does_have_at_least_one_non_dir_and_one_dir);
        CU_add_test(suite, "should_sort_the_non_directory_file_operands_by_ascii_by_default", should_sort_the_non_directory_file_operands_by_ascii_by_default);
        CU_add_test(suite, "should_sort_the_directory_file_operands_by_ascii_by_default", should_sort_the_directory_file_operands_by_ascii_by_default);
        CU_add_test(suite, "should_sort_file_operands_by_modification_time_with_ascii_name_ties_when_t_option_is_active", should_sort_file_operands_by_modification_time_with_ascii_name_ties_when_t_option_is_active);
        CU_add_test(suite, "should_reverse_modification_time_sorting_when_r_option_is_also_active", should_reverse_modification_time_sorting_when_r_option_is_also_active);
        CU_add_test(suite, "should_parse_the_option_and_file_operands_if_the_option_was_the_first_specified_argument", should_parse_the_option_and_file_operands_if_the_option_was_the_first_specified_argument);
        CU_add_test(suite, "should_parse_the_option_and_file_operands_if_the_option_was_a_middle_specified_argument", should_parse_the_option_and_file_operands_if_the_option_was_a_middle_specified_argument);
        CU_add_test(suite, "should_parse_the_option_and_file_operands_if_the_option_was_the_last_specified_argument", should_parse_the_option_and_file_operands_if_the_option_was_the_last_specified_argument);
        CU_add_test(suite, "should_parse_the_recursive_option", should_parse_the_recursive_option);
        CU_add_test(suite, "should_parse_the_a_option", should_parse_the_a_option);
        CU_add_test(suite, "should_parse_multiple_options_in_one_argument", should_parse_multiple_options_in_one_argument);
        CU_add_test(suite, "should_parse_the_r_option", should_parse_the_r_option);
        CU_add_test(suite, "should_parse_the_t_option", should_parse_the_t_option);
        CU_add_test(suite, "should_sort_file_operands_in_reverse_order_when_r_option_is_active", should_sort_file_operands_in_reverse_order_when_r_option_is_active);
        CU_add_test(suite, "should_parse_the_long_format_option", should_parse_the_long_format_option);
        CU_add_test(suite, "should_return_true_for_long_format_if_the_option_is_active", should_return_true_for_long_format_if_the_option_is_active);
        CU_add_test(suite, "should_return_false_for_long_format_if_the_option_is_not_active", should_return_false_for_long_format_if_the_option_is_not_active);
        CU_add_test(suite, "should_return_true_for_stdout_terminal_if_stdout_is_a_terminal", should_return_true_for_stdout_terminal_if_stdout_is_a_terminal);
        CU_add_test(suite, "should_return_false_for_stdout_terminal_if_stdout_is_not_a_terminal", should_return_false_for_stdout_terminal_if_stdout_is_not_a_terminal);
        CU_add_test(suite, "should_return_false_for_stdout_terminal_if_NULL_parsed_arguments_are_passed", should_return_false_for_stdout_terminal_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_not_retrieve_advanced_stats_without_long_format", should_not_retrieve_advanced_stats_without_long_format);
        CU_add_test(suite, "should_retrieve_advanced_stats_with_long_format", should_retrieve_advanced_stats_with_long_format);
        CU_add_test(suite, "should_return_default_settings_if_NULL_parsed_arguments_are_passed", should_return_default_settings_if_NULL_parsed_arguments_are_passed);
        CU_add_test(suite, "should_keep_default_format_and_filtering_when_no_options_are_specified", should_keep_default_format_and_filtering_when_no_options_are_specified);
        CU_add_test(suite, "should_enable_recursion_when_R_is_specified_without_operands", should_enable_recursion_when_R_is_specified_without_operands);
        CU_add_test(suite, "should_return_false_for_has_option_if_the_specified_option_was_NOT_parsed", should_return_false_for_has_option_if_the_specified_option_was_NOT_parsed);
        CU_add_test(suite, "should_return_true_for_has_option_if_the_specified_option_was_parsed", should_return_true_for_has_option_if_the_specified_option_was_parsed);
        CU_add_test(suite, "should_return_false_for_is_file_operand_if_NULL_parsed_arguments_are_specified", should_return_false_for_is_file_operand_if_NULL_parsed_arguments_are_specified);
        CU_add_test(suite, "should_return_false_for_is_file_operand_if_invalid_file_is_specified", should_return_false_for_is_file_operand_if_invalid_file_is_specified);
        CU_add_test(suite, "should_return_false_for_is_file_operand_if_the_specified_file_was_not_passed_as_an_operand", should_return_false_for_is_file_operand_if_the_specified_file_was_not_passed_as_an_operand);
        CU_add_test(suite, "should_return_true_for_is_file_operand_if_the_specified_file_was_passed_as_an_operand", should_return_true_for_is_file_operand_if_the_specified_file_was_passed_as_an_operand);
        CU_add_test(suite, "should_be_created_correctly_even_if_current_directory_is_invalid_if_no_parameters_were_specified", should_be_created_correctly_even_if_current_directory_is_invalid_if_no_parameters_were_specified);
        CU_add_test(suite, "should_be_created_correctly_even_if_current_directory_is_invalid_and_was_specified", should_be_created_correctly_even_if_current_directory_is_invalid_and_was_specified);
        CU_add_test(suite, "should_be_created_correctly_even_if_the_specified_argument_cannot_be_accessed", should_be_created_correctly_even_if_the_specified_argument_cannot_be_accessed);
        CU_add_test(suite, "should_be_created_correctly_even_if_one_argument_cannot_be_accessed", should_be_created_correctly_even_if_one_argument_cannot_be_accessed);
        CU_add_test(suite, "should_be_created_correctly_even_if_one_argument_cannot_be_accessed_with_multiple_mixed_file_operands", should_be_created_correctly_even_if_one_argument_cannot_be_accessed_with_multiple_mixed_file_operands);
        CU_add_test(suite, "should_be_created_correctly_even_if_the_specified_arguments_cannot_be_accessed", should_be_created_correctly_even_if_the_specified_arguments_cannot_be_accessed);
        CU_add_test(suite, "should_be_created_correctly_even_if_some_arguments_cannot_be_accessed", should_be_created_correctly_even_if_some_arguments_cannot_be_accessed);
    }
}
