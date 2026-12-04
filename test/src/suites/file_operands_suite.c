#include <stdlib.h>
#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "file_operands.h"
#include "mocks.h"

#define SUITE_NAME "file_operands"

static void test_setup(void)
{
    vfs_mock_reset();
    reset_printing_buffer();
}

static void test_teardown(void)
{
    vfs_mock_reset();
}

static void should_keep_duplicate_operands_and_their_own_stats(void)
{
    const t_vfs_mock_entry tree[] = { MOCK_FILE("file"), MOCK_NULL_TERMINATOR() };
    const char *args[] = { "-U", "file", "", "file", NULL };
    t_listing_options policy = options_parse(args).options;
    vfs_mock_setup(tree);
    t_file_operands *set = file_operands_parse(args, 3, policy);

    CU_ASSERT_EQUAL(file_operands_get_count(set, OPERANDS_ORIGINAL), 3);
    CU_ASSERT_STRING_EQUAL(file_operands_get_at(set, OPERANDS_ORIGINAL, 1).name, "");
    CU_ASSERT_EQUAL(file_operands_get_count(set, OPERANDS_FILES), 2);
    t_operand first = file_operands_get_at(set, OPERANDS_FILES, 0);
    t_operand second = file_operands_get_at(set, OPERANDS_FILES, 1);
    CU_ASSERT_STRING_EQUAL(first.name, "file");
    CU_ASSERT_STRING_EQUAL(second.name, "file");
    CU_ASSERT_PTR_NOT_EQUAL(first.stats, second.stats);
    CU_ASSERT_PTR_EQUAL(second.stats, file_operands_get_at(set, OPERANDS_ORIGINAL, 2).stats);
    CU_ASSERT_TRUE(file_operands_failed(set));
    file_operands_destroy(&set);
    CU_ASSERT_PTR_NULL(set);
}

static void should_keep_the_implicit_directory_without_retrieving_metadata(void)
{
    t_file_operands *set = file_operands_parse(NULL, 0, options_parse(NULL).options);
    t_operand operand = file_operands_get_at(set, OPERANDS_DIRECTORIES, 0);
    CU_ASSERT_STRING_EQUAL(operand.name, ".");
    CU_ASSERT_PTR_NULL(operand.stats);
    CU_ASSERT_EQUAL(file_operands_get_count(set, OPERANDS_FILES), 0);
    CU_ASSERT_FALSE(file_operands_failed(set));
    file_operands_destroy(&set);
}

static void should_group_followed_links_by_resolved_type(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_SYMLINK("link", "dir"), MOCK_DIR("dir", "child"), MOCK_NULL_TERMINATOR()
    };
    const char *args[] = { "link", NULL };
    vfs_mock_setup(tree);
    t_listing_options policy = options_parse(args).options;
    t_file_operands *set = file_operands_parse(args, 1, policy);
    CU_ASSERT_EQUAL(file_stats_get_type(file_operands_get_at(set, OPERANDS_DIRECTORIES, 0).stats),
        FILE_TYPE_DIRECTORY);
    file_operands_destroy(&set);
    policy.dereference_symlinks = 0;
    set = file_operands_parse(args, 1, policy);
    CU_ASSERT_EQUAL(file_stats_get_type(file_operands_get_at(set, OPERANDS_FILES, 0).stats),
        FILE_TYPE_SYMLINK);
    file_operands_destroy(&set);
}

static void should_reject_invalid_input_and_return_empty_views(void)
{
    t_listing_options policy = options_parse(NULL).options;
    CU_ASSERT_PTR_NULL(file_operands_parse(NULL, -1, policy));
    CU_ASSERT_PTR_NULL(file_operands_parse(NULL, 1, policy));
    CU_ASSERT_PTR_NULL(file_operands_get_at(NULL, OPERANDS_FILES, 0).name);
    CU_ASSERT_PTR_NULL(file_operands_get_at(NULL, OPERANDS_DIRECTORIES, 0).stats);
    CU_ASSERT_EQUAL(file_operands_get_count(NULL, OPERANDS_ORIGINAL), 0);
}

void register_file_operands_suite(void)
{
    CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, test_setup, test_teardown);
    if (suite == NULL)
        return;
    CU_add_test(suite, "independent duplicate operands", should_keep_duplicate_operands_and_their_own_stats);
    CU_add_test(suite, "implicit directory", should_keep_the_implicit_directory_without_retrieving_metadata);
    CU_add_test(suite, "followed links", should_group_followed_links_by_resolved_type);
    CU_add_test(suite, "invalid inputs", should_reject_invalid_input_and_return_empty_views);
}
