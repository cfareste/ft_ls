#include <stdlib.h>
#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "path_builder.h"

#define SUITE_NAME "path_builder"

static char *sut = NULL;

static void test_teardown(void)
{
    free(sut);
    sut = NULL;
}

static void should_return_NULL_if_directory_path_is_NULL(void)
{
    sut = build_path(NULL, "valid_path");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_directory_path_is_empty(void)
{
    sut = build_path("", "valid_path");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_child_path_is_NULL(void)
{
    sut = build_path("valid_dir/", NULL);

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_child_path_is_empty(void)
{
    sut = build_path("valid_dir/", "");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_directory_path_is_NULL_when_building_full_path(void)
{
    sut = build_full_path(NULL, "valid_path");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_directory_path_is_empty_when_building_full_path(void)
{
    sut = build_full_path("", "valid_path");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_child_path_is_NULL_when_building_full_path(void)
{
    sut = build_full_path("valid_dir/", NULL);

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_NULL_if_child_path_is_empty_when_building_full_path(void)
{
    sut = build_full_path("valid_dir/", "");

    CU_ASSERT_PTR_NULL(sut);
}

static void should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it(void)
{
    sut = build_path("dir/", "file");

    CU_ASSERT_STRING_EQUAL(sut, "dir/file");
}

static void should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it(void)
{
    sut = build_path("dir", "file");

    CU_ASSERT_STRING_EQUAL(sut, "dir/file");
}

static void should_return_a_copy_of_the_child_path_if_the_directory_path_is_current_directory(void)
{
    sut = build_path(".", "file");

    CU_ASSERT_STRING_EQUAL(sut, "file");
}

static void should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it_when_building_full_path(void)
{
    sut = build_full_path("dir/", "file");

    CU_ASSERT_STRING_EQUAL(sut, "dir/file");
}

static void should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it_when_building_full_path(void)
{
    sut = build_full_path("dir", "file");

    CU_ASSERT_STRING_EQUAL(sut, "dir/file");
}

static void should_build_the_full_path_even_if_the_directory_path_is_current_directory(void)
{
    sut = build_full_path(".", "file");

    CU_ASSERT_STRING_EQUAL(sut, "./file");
}

static void should_join_only_the_requested_path_segments(void)
{
    sut = build_full_path_with_lengths("dir/ignored", 3, "child.txt", 5);
    CU_ASSERT_STRING_EQUAL(sut, "dir/child");
    free(sut);
    sut = build_full_path_with_lengths("/ignored", 1, "child.txt", 5);
    CU_ASSERT_STRING_EQUAL(sut, "/child");
}

static void should_reject_missing_segments_in_length_based_paths(void)
{
    CU_ASSERT_PTR_NULL(build_full_path_with_lengths(NULL, 1, "file", 4));
    CU_ASSERT_PTR_NULL(build_full_path_with_lengths("dir", 0, "file", 4));
    CU_ASSERT_PTR_NULL(build_full_path_with_lengths("dir", 3, NULL, 0));
}

void register_path_builder_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, NULL, test_teardown);

    if (suite != NULL)
    {
        CU_add_test(suite, "join only the requested path segments", should_join_only_the_requested_path_segments);
        CU_add_test(suite, "reject missing segments in length based paths", should_reject_missing_segments_in_length_based_paths);
        CU_add_test(suite, "should_return_NULL_if_directory_path_is_NULL", should_return_NULL_if_directory_path_is_NULL);
        CU_add_test(suite, "should_return_NULL_if_directory_path_is_empty", should_return_NULL_if_directory_path_is_empty);
        CU_add_test(suite, "should_return_NULL_if_child_path_is_NULL", should_return_NULL_if_child_path_is_NULL);
        CU_add_test(suite, "should_return_NULL_if_child_path_is_empty", should_return_NULL_if_child_path_is_empty);
        CU_add_test(suite, "should_return_NULL_if_directory_path_is_NULL_when_building_full_path", should_return_NULL_if_directory_path_is_NULL_when_building_full_path);
        CU_add_test(suite, "should_return_NULL_if_directory_path_is_empty_when_building_full_path", should_return_NULL_if_directory_path_is_empty_when_building_full_path);
        CU_add_test(suite, "should_return_NULL_if_child_path_is_NULL_when_building_full_path", should_return_NULL_if_child_path_is_NULL_when_building_full_path);
        CU_add_test(suite, "should_return_NULL_if_child_path_is_empty_when_building_full_path", should_return_NULL_if_child_path_is_empty_when_building_full_path);
        CU_add_test(suite, "should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it", should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it);
        CU_add_test(suite, "should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it", should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it);
        CU_add_test(suite, "should_return_a_copy_of_the_child_path_if_the_directory_path_is_current_directory", should_return_a_copy_of_the_child_path_if_the_directory_path_is_current_directory);
        CU_add_test(suite, "should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it_when_building_full_path", should_return_the_built_path_without_adding_a_slash_if_directory_already_had_it_when_building_full_path);
        CU_add_test(suite, "should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it_when_building_full_path", should_return_the_built_path_adding_a_slash_if_directory_does_not_have_it_when_building_full_path);
        CU_add_test(suite, "should_build_the_full_path_even_if_the_directory_path_is_current_directory", should_build_the_full_path_even_if_the_directory_path_is_current_directory);
    }
}
