#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "options.h"

#define SUITE_NAME "options"

static void should_resolve_defaults_without_options(void)
{
    const char *arguments[] = { "file", NULL };
    const t_options result = options_parse(arguments);

    CU_ASSERT_EQUAL(result.invalid_option, '\0');
    CU_ASSERT_EQUAL(result.option_argument_count, 0);
    CU_ASSERT_EQUAL(result.listing.format, FORMAT_SINGLE_COLUMN);
    CU_ASSERT_EQUAL(result.listing.sort.type, SORT_NAME);
    CU_ASSERT_EQUAL(result.listing.sort.time_type, TIME_MTIME);
    CU_ASSERT_TRUE(result.listing.print_owner);
    CU_ASSERT_TRUE(result.listing.filter_hidden_files);
    CU_ASSERT_TRUE(result.listing.dereference_symlinks);
    CU_ASSERT_FALSE(result.listing.sort.reverse);
    CU_ASSERT_FALSE(result.listing.immediate_dirs);
    CU_ASSERT_FALSE(result.listing.recursion);
    CU_ASSERT_FALSE(result.listing.color_files);
}

static void should_resolve_defaults_for_null_arguments(void)
{
    const t_options result = options_parse(NULL);

    CU_ASSERT_EQUAL(result.invalid_option, '\0');
    CU_ASSERT_EQUAL(result.option_argument_count, 0);
    CU_ASSERT_EQUAL(result.listing.format, FORMAT_SINGLE_COLUMN);
    CU_ASSERT_EQUAL(result.listing.sort.type, SORT_NAME);
}

static void should_accumulate_independent_settings_and_count_option_arguments(void)
{
    const char *arguments[] = { "-Raltr", "file", "--color", NULL };
    const t_options result = options_parse(arguments);

    CU_ASSERT_EQUAL(result.invalid_option, '\0');
    CU_ASSERT_EQUAL(result.option_argument_count, 2);
    CU_ASSERT_EQUAL(result.listing.format, FORMAT_LONG);
    CU_ASSERT_EQUAL(result.listing.sort.type, SORT_TIME);
    CU_ASSERT_EQUAL(result.listing.sort.time_type, TIME_MTIME);
    CU_ASSERT_TRUE(result.listing.print_owner);
    CU_ASSERT_FALSE(result.listing.filter_hidden_files);
    CU_ASSERT_FALSE(result.listing.dereference_symlinks);
    CU_ASSERT_TRUE(result.listing.sort.reverse);
    CU_ASSERT_TRUE(result.listing.recursion);
    CU_ASSERT_TRUE(result.listing.color_files);
}

static void should_use_the_last_explicit_format_and_preserve_owner_preference(void)
{
    const char *columns[] = { "-lg", "-C", NULL };
    const char *long_without_owner[] = { "-Cgl", NULL };
    const t_options column_result = options_parse(columns);
    const t_options long_result = options_parse(long_without_owner);

    CU_ASSERT_EQUAL(column_result.invalid_option, '\0');
    CU_ASSERT_EQUAL(column_result.listing.format, FORMAT_COLUMNS);
    CU_ASSERT_FALSE(column_result.listing.print_owner);
    CU_ASSERT_TRUE(column_result.listing.dereference_symlinks);
    CU_ASSERT_EQUAL(long_result.invalid_option, '\0');
    CU_ASSERT_EQUAL(long_result.listing.format, FORMAT_LONG);
    CU_ASSERT_FALSE(long_result.listing.print_owner);
    CU_ASSERT_FALSE(long_result.listing.dereference_symlinks);
}

#define TIME_SORT_CASE_COUNT 12

static void should_resolve_explicit_and_implicit_time_sorting(void)
{
    const struct {
        const char *flags;
        t_sort_type sort_type;
        t_time_type time_type;
    } cases[TIME_SORT_CASE_COUNT] = {
        { "-u", SORT_TIME, TIME_ATIME },
        { "-ut", SORT_TIME, TIME_ATIME },
        { "-lu", SORT_NAME, TIME_ATIME },
        { "-gu", SORT_NAME, TIME_ATIME },
        { "-lut", SORT_TIME, TIME_ATIME },
        { "-gut", SORT_TIME, TIME_ATIME },
        { "-uUlC", SORT_NONE, TIME_ATIME },
        { "-luC", SORT_TIME, TIME_ATIME },
        { "-tU", SORT_NONE, TIME_MTIME },
        { "-Ut", SORT_TIME, TIME_MTIME },
        { "-tfu", SORT_NONE, TIME_ATIME },
        { "-fut", SORT_TIME, TIME_ATIME }
    };

    for (unsigned int i = 0; i < TIME_SORT_CASE_COUNT; i++)
    {
        const char *arguments[] = { cases[i].flags, NULL };
        const t_options result = options_parse(arguments);

        CU_ASSERT_EQUAL(result.invalid_option, '\0');
        CU_ASSERT_EQUAL(result.listing.sort.type, cases[i].sort_type);
        CU_ASSERT_EQUAL(result.listing.sort.time_type, cases[i].time_type);
    }
}

static void should_apply_f_settings_including_when_sort_is_overridden(void)
{
    const char *arguments[] = { "-lf", "--color", "-t", NULL };
    const char *f_arguments[] = { "-f", NULL };
    const t_options result = options_parse(arguments);
    const t_options f_result = options_parse(f_arguments);

    CU_ASSERT_EQUAL(result.invalid_option, '\0');
    CU_ASSERT_EQUAL(result.listing.format, FORMAT_LONG);
    CU_ASSERT_EQUAL(result.listing.sort.type, SORT_TIME);
    CU_ASSERT_TRUE(result.listing.color_files);
    CU_ASSERT_FALSE(result.listing.filter_hidden_files);
    CU_ASSERT_EQUAL(f_result.invalid_option, '\0');
    CU_ASSERT_EQUAL(f_result.listing.format, FORMAT_SINGLE_COLUMN);
    CU_ASSERT_EQUAL(f_result.listing.sort.type, SORT_NONE);
    CU_ASSERT_FALSE(f_result.listing.filter_hidden_files);
}

static void should_disable_recursion_and_dereferencing_for_immediate_directories(void)
{
    const char *first[] = { "-d", "-RC", NULL };
    const char *last[] = { "-Rd", NULL };
    const t_options first_result = options_parse(first);
    const t_options last_result = options_parse(last);

    CU_ASSERT_EQUAL(first_result.invalid_option, '\0');
    CU_ASSERT_TRUE(first_result.listing.immediate_dirs);
    CU_ASSERT_FALSE(first_result.listing.recursion);
    CU_ASSERT_FALSE(first_result.listing.dereference_symlinks);
    CU_ASSERT_EQUAL(last_result.invalid_option, '\0');
    CU_ASSERT_TRUE(last_result.listing.immediate_dirs);
    CU_ASSERT_FALSE(last_result.listing.recursion);
    CU_ASSERT_FALSE(last_result.listing.dereference_symlinks);
}

static void should_count_only_the_option_when_a_lone_dash_is_also_passed(void)
{
    const char *arguments[] = { "-", "-l", NULL };
    const t_options result = options_parse(arguments);

    CU_ASSERT_EQUAL(result.invalid_option, '\0');
    CU_ASSERT_EQUAL(result.option_argument_count, 1);
    CU_ASSERT_EQUAL(result.listing.format, FORMAT_LONG);
}

static void should_return_the_first_unsupported_option_character(void)
{
    const char *arguments[] = { "-laX", "-z", NULL };
    const t_options result = options_parse(arguments);

    CU_ASSERT_EQUAL(result.invalid_option, 'X');
}

static void should_treat_missing_options_as_basic_listing_inputs(void)
{
    CU_ASSERT_EQUAL(options_get_metadata_level(NULL), METADATA_BASIC);
    CU_ASSERT_FALSE(options_is_option_argument(NULL));
    CU_ASSERT_FALSE(options_is_option_argument(""));
}

void register_options_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, NULL, NULL);

    if (suite == NULL)
        return ;

    CU_add_test(suite, "treat missing options as basic listing inputs", should_treat_missing_options_as_basic_listing_inputs);
    CU_add_test(suite, "should_resolve_defaults_without_options", should_resolve_defaults_without_options);
    CU_add_test(suite, "should_resolve_defaults_for_null_arguments", should_resolve_defaults_for_null_arguments);
    CU_add_test(suite, "should_accumulate_independent_settings_and_count_option_arguments", should_accumulate_independent_settings_and_count_option_arguments);
    CU_add_test(suite, "should_use_the_last_explicit_format_and_preserve_owner_preference", should_use_the_last_explicit_format_and_preserve_owner_preference);
    CU_add_test(suite, "should_resolve_explicit_and_implicit_time_sorting", should_resolve_explicit_and_implicit_time_sorting);
    CU_add_test(suite, "should_apply_f_settings_including_when_sort_is_overridden", should_apply_f_settings_including_when_sort_is_overridden);
    CU_add_test(suite, "should_disable_recursion_and_dereferencing_for_immediate_directories", should_disable_recursion_and_dereferencing_for_immediate_directories);
    CU_add_test(suite, "should_count_only_the_option_when_a_lone_dash_is_also_passed", should_count_only_the_option_when_a_lone_dash_is_also_passed);
    CU_add_test(suite, "should_return_the_first_unsupported_option_character", should_return_the_first_unsupported_option_character);
}
