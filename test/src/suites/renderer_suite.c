#include <stdint.h>
#include "parsed_arguments.h"
#include "file_entry_array.h"
#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "renderer.h"
#include "render_strategies.h"
#include "render_colors.h"
#include "mocks.h"


#define SUITE_NAME "renderer"
#define MIXED_WIDTH_NAME_COUNT 4
#define UNIFORM_NAME_COUNT 6

static t_result *parsed_arguments_result;
static t_parsed_arguments *parsed_arguments;

static void test_setup(void)
{
    reset_printing_buffer();
    vfs_mock_reset();
}

static void test_teardown(void)
{
    result_destroy(&parsed_arguments_result);
    parsed_arguments_destroy(&parsed_arguments);
}

static void get_parsed_arguments_result(const int argc, const char **args)
{
    parsed_arguments_result = parse_arguments(argc, args);
    parsed_arguments = result_get_value(parsed_arguments_result);
}

static t_file_entry *create_failed_entry(const char *name, const char *link_target)
{
    t_file_entry *entry = file_entry_create(name, NULL, NULL);

    if (link_target != NULL)
    {
        file_entry_set_type(entry, FILE_TYPE_SYMLINK);
        file_entry_set_link_target(entry, link_target);
        file_entry_set_type(entry, FILE_TYPE_UNKNOWN);
    }
    return entry;
}

static void should_print_single_column_entries_when_the_strategy_is_called_directly(void)
{
    t_file_entry_array *entries = file_entry_array_create();

    single_column_strategy(NULL, NULL);
    single_column_strategy(NULL, entries);
    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_push(entries, file_entry_create("first", NULL, NULL));
    file_entry_array_push(entries, file_entry_create("second", NULL, NULL));
    single_column_strategy(NULL, entries);

    CU_ASSERT(verify_that_the_output_printed_is("first\nsecond\n"));
    file_entry_array_destroy(&entries);
}

static void should_apply_extension_and_executable_colors(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "--color", "file", NULL };
    get_parsed_arguments_result(2, args);

    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create("archive.zip", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("image.png", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("song.mp3", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("backup~", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("program", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_OWNER_EXECUTE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("Makefile", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));
    file_entry_array_push(entries, file_entry_create("linked.zip", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 2,
        .author = NULL, .group = NULL, .size = 0,
        .modification_date = (t_date){0}
    }));

    single_column_strategy(parsed_arguments, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "\033[01;31marchive.zip\033[0m\n"
        "\033[01;35mimage.png\033[0m\n"
        "\033[00;36msong.mp3\033[0m\n"
        "\033[00;90mbackup~\033[0m\n"
        "\033[01;32mprogram\033[0m\n"
        "Makefile\n"
        "\033[01;31mlinked.zip\033[0m\n"));

    file_entry_array_destroy(&entries);
}

static void should_color_symlinks_and_their_targets_and_mark_broken_links(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK("link", "target"),
        MOCK_ENTRY("target", S_IFREG | 0755, NULL, NULL, NO_ERRORS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "--color", "link", NULL };
    get_parsed_arguments_result(2, args);
    t_file_entry *entry = file_entry_create("link", NULL, NULL);
    file_entry_set_type(entry, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(entry, "target");

    trace_start();
    render_colors_print_name(parsed_arguments, entry, NAME_WITH_LINK_TARGET);
    CU_ASSERT_STRING_EQUAL(trace_finish(), "stat link\n");
    CU_ASSERT(verify_that_the_output_printed_is(
        "\033[01;36mlink\033[0m -> \033[01;32mtarget\033[0m"));

    reset_printing_buffer();
    t_file_entry *broken_entry = file_entry_create("broken", NULL, NULL);
    file_entry_set_type(broken_entry, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(broken_entry, "missing");
    render_colors_print_name(parsed_arguments, broken_entry, NAME_WITH_LINK_TARGET);
    CU_ASSERT(verify_that_the_output_printed_is(
        "\033[40;31;01mbroken\033[0m -> \033[40;31;01mmissing\033[0m"));

    file_entry_destroy(&entry);
    file_entry_destroy(&broken_entry);
}

static void should_resolve_a_colored_link_once_even_when_hiding_the_target(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_SYMLINK("dir/link", "target"),
        MOCK_FILE("target"),
        MOCK_NULL_TERMINATOR()
    };
    const char *args[] = { "--color", NULL };
    const t_file_metadata metadata = {
        .type = FILE_TYPE_SYMLINK,
        .link_target = "target"
    };
    t_file_entry *entry = file_entry_create("link", "dir/link", &metadata);

    vfs_mock_setup(tree);
    get_parsed_arguments_result(1, args);
    trace_start();
    render_colors_print_name(parsed_arguments, entry, NAME_ONLY);
    CU_ASSERT_STRING_EQUAL(trace_finish(), "stat dir/link\n");
    CU_ASSERT(verify_that_the_output_printed_is("\033[01;36mlink\033[0m"));
    file_entry_destroy(&entry);
}

static void should_print_a_plain_link_target_without_following_it(void)
{
    const t_file_metadata metadata = {
        .type = FILE_TYPE_SYMLINK,
        .link_target = "../missing"
    };
    t_file_entry *entry = file_entry_create("link", "dir/link", &metadata);

    trace_start();
    render_colors_print_name(NULL, entry, NAME_WITH_LINK_TARGET);
    CU_ASSERT_STRING_EQUAL(trace_finish(), "");
    CU_ASSERT(verify_that_the_output_printed_is("link -> ../missing"));
    file_entry_destroy(&entry);
}

static void should_leave_single_column_directory_prefix_empty(void)
{
    t_file_entry_array *entries = file_entry_array_create();

    directory_entries_prefix_single_column_strategy(NULL, NULL);
    directory_entries_prefix_single_column_strategy(NULL, entries);
    file_entry_array_push(entries, file_entry_create("entry", NULL, NULL));
    directory_entries_prefix_single_column_strategy(NULL, entries);

    CU_ASSERT(verify_that_no_output_was_printed());
    file_entry_array_destroy(&entries);
}

static void should_print_entries_column_by_column_within_the_terminal_width(void)
{
    const char *names[UNIFORM_NAME_COUNT] = { "a", "b", "c", "d", "e", "f" };
    t_file_entry_array *entries = file_entry_array_create();

    MOCK_STDOUT_IS_TTY();
    MOCK_TERMINAL_COLUMNS(9);
    const char *args[] = { "-C", NULL };
    get_parsed_arguments_result(1, args);
    for (size_t i = 0; i < UNIFORM_NAME_COUNT; i++)
        file_entry_array_push(entries, file_entry_create(names[i], NULL, NULL));

    multi_column_strategy(parsed_arguments, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "a  c  e\n"
        "b  d  f\n"));
    file_entry_array_destroy(&entries);
}

static void should_account_for_different_column_widths_when_selecting_a_layout(void)
{
    const char *names[MIXED_WIDTH_NAME_COUNT] = { "a", "12345", "c", "d" };
    t_file_entry_array *entries = file_entry_array_create();

    MOCK_STDOUT_IS_TTY();
    MOCK_TERMINAL_COLUMNS(12);
    const char *args[] = { "-C", NULL };
    get_parsed_arguments_result(1, args);
    for (size_t i = 0; i < MIXED_WIDTH_NAME_COUNT; i++)
        file_entry_array_push(entries, file_entry_create(names[i], NULL, NULL));

    multi_column_strategy(parsed_arguments, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "a      c\n"
        "12345  d\n"));
    file_entry_array_destroy(&entries);
}

static void should_print_the_long_format_block_total_when_the_strategy_is_called_directly(void)
{
    t_file_entry_array *entries = file_entry_array_create();
    t_file_entry *entry = file_entry_create("entry", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 5
    });

    directory_entries_prefix_long_format_strategy(NULL, NULL);
    CU_ASSERT(verify_that_the_output_printed_is("total 0\n"));

    reset_printing_buffer();
    file_entry_array_push(entries, entry);
    directory_entries_prefix_long_format_strategy(NULL, entries);

    CU_ASSERT(verify_that_the_output_printed_is("total 3\n"));
    file_entry_array_destroy(&entries);
}

static void should_render_successful_and_failed_entries_when_long_format_strategy_is_called_directly(void)
{
    const t_date date = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    t_file_entry_array *entries = file_entry_array_create();

    long_format_strategy(NULL, NULL);
    long_format_strategy(NULL, entries);
    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_push(entries, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = "alice", .group = "staff", .size = 12,
        .modification_date = date
    }));
    file_entry_array_push(entries, create_failed_entry("broken", NULL));
    long_format_strategy(NULL, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "---------- 1 alice staff 12 Jan  1 00:00 file",
        "?--------- ? ?     ?      ? ?            broken"));
    file_entry_array_destroy(&entries);
}

static void should_create_a_context(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { NULL };
    get_parsed_arguments_result(0, args);
    t_render_context *context = render_context_create(parsed_arguments);

    CU_ASSERT_PTR_NOT_NULL(context);

    render_context_destroy(&context);
}

static void should_return_NULL_when_creating_a_context_if_null_parsed_args_are_specified(void)
{
    t_render_context *context = render_context_create(NULL);

    CU_ASSERT_PTR_NULL(context);

    render_context_destroy(&context);
}

static void should_destroy_a_context(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { NULL };
    get_parsed_arguments_result(0, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_context_destroy(&context);

    CU_ASSERT_PTR_NULL(context);
}

static void should_not_fail_to_destroy_a_context_when_a_null_pointer_is_passed(void)
{
    render_context_destroy(NULL);
}

static void should_not_fail_to_destroy_a_context_when_an_already_null_context_is_passed(void)
{
    t_render_context *invalid = NULL;

    render_context_destroy(&invalid);
}

static void should_not_render_anything_if_the_context_is_null(void)
{
    t_file_entry_array *file_entry_array = file_entry_array_create();
    t_file_entry *file_entry = file_entry_create("valid", NULL, NULL);
    file_entry_array_push(file_entry_array, file_entry);

    render_entries(NULL, file_entry_array);

    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_destroy(&file_entry_array);
}

static void should_not_render_anything_if_the_file_entry_array_is_null(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { NULL };
    get_parsed_arguments_result(0, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, NULL);

    CU_ASSERT(verify_that_no_output_was_printed());

    render_context_destroy(&context);
}

static void should_render_the_name_of_the_entry_with_a_file_entry_array_of_one_element(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *expected_file_name = "file";
    const char *args[] = { expected_file_name, NULL };
    get_parsed_arguments_result(1, args);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    t_file_entry *file_entry = file_entry_create(expected_file_name, NULL, NULL);
    file_entry_array_push(file_entry_array, file_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is("%s\n", expected_file_name));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_the_name_of_every_entry_with_a_file_entry_array_of_various_elements_separated_by_new_lines(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_FILE("file3"),
        MOCK_FILE("file4"),
        MOCK_FILE("file5"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file", "file2", "file3", "file4", "file5", NULL };
    get_parsed_arguments_result(5, args);
    t_render_context *context = render_context_create(parsed_arguments);
    const char *expected_file_name[] = { "file", "file2", "file3", "file4", "file5" };
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[0], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[1], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[2], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[3], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[4], NULL, NULL));

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n%s\n%s\n",
        expected_file_name[0],
        expected_file_name[1],
        expected_file_name[2],
        expected_file_name[3],
        expected_file_name[4]
    ));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_a_directory_if_a_NULL_context_is_provided(void)
{
    t_file_entry_array *file_entry_array = file_entry_array_create();

    render_directory(NULL, "valid", file_entry_array);

    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_destroy(&file_entry_array);
}

static void should_not_render_a_directory_if_a_NULL_directory_header_is_provided(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "dir2", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, NULL));

    render_directory(context, NULL, file_entry_array);

    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_a_directory_if_an_empty_directory_header_is_provided(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "dir2", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, NULL));

    render_directory(context, "", file_entry_array);

    CU_ASSERT(verify_that_no_output_was_printed());

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_a_directory_if_a_NULL_file_entry_array_is_provided(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "dir2", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_directory(context, "valid", NULL);

    CU_ASSERT(verify_that_no_output_was_printed());

    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_not_render_a_dir_header_if_its_not_needed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *expected_file_name[] = { "file", "file2", "file3" };
    const char *dir_header = "dir";
    const char *args[] = { "dir", NULL };
    get_parsed_arguments_result(1, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[0], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[1], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[2], NULL, NULL));

    render_directory(context, dir_header, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n",
        expected_file_name[0],
        expected_file_name[1],
        expected_file_name[2]
    ));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_a_leading_dir_header_newline_if_its_the_first_render(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *expected_file_name[] = { "file", "file2", "file3" };
    const char *dir_header = "dir";
    const char *args[] = { "dir", "dir2", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[0], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[1], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[2], NULL, NULL));

    render_directory(context, dir_header, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s:\n%s\n%s\n%s\n",
        dir_header,
        expected_file_name[0],
        expected_file_name[1],
        expected_file_name[2]
    ));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_a_leading_dir_header_newline_if_its_not_first_render(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_DIR("dir2", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *expected_file_name[] = { "file", "file2" };
    const char *dir_header = "dir";
    const char *args[] = { "dir", "dir2", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[0], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[1], NULL, NULL));

    render_directory(context, dir_header, file_entry_array);
    render_directory(context, dir_header, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s:\n"
        "%s\n%s\n"
        "\n%s:\n"
        "%s\n%s\n",
        dir_header,
        expected_file_name[0],
        expected_file_name[1],
        dir_header,
        expected_file_name[0],
        expected_file_name[1]
    ));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_a_dir_header_if_the_recursive_option_was_specified(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", "..", "file", "file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *expected_file_name[] = { "file", "file2" };
    const char *dir_header = "dir";
    const char *args[] = { "dir" , "-R", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[0], NULL, NULL));
    file_entry_array_push(file_entry_array, file_entry_create(expected_file_name[1], NULL, NULL));

    render_directory(context, dir_header, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s:\n%s\n%s\n",
        dir_header,
        expected_file_name[0],
        expected_file_name[1]
    ));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_the_types_separator_if_NULL_context_is_passed(void)
{
    render_types_separator(NULL);

    CU_ASSERT(verify_that_no_output_was_printed());
}

static void should_render_the_types_separator_if_has_at_least_one_non_dir_and_one_dir(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "dir", "file", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_types_separator(context);

    CU_ASSERT(verify_that_the_output_printed_is("\n"));

    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_not_render_the_types_separator_if_doesnt_have_at_least_one_non_dir_and_one_dir(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "file2", "file", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_types_separator(context);

    CU_ASSERT(verify_that_no_output_was_printed());

    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_one_entry_with_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file",
            MOCK_HARDLINK_COUNT(2),
            MOCK_AUTHOR("bob"),
            MOCK_GROUP("developers"),
            MOCK_SIZE(1024),
            MOCK_MODIFICATION_TIME(12, 12, 2025, 12, 30, 00)
        ),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", NULL };
    get_parsed_arguments_result(2, args);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    t_file_entry *entry = file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_OTHER_READ, .link_count = 2, .author = "bob", .group = "developers", .size = 1024, .modification_date = (t_date){
        .timestamp = vfs_mock_make_timestamp(12, 12, 2100, 12, 30, 0)
    }
    });
    file_entry_set_type(entry, FILE_TYPE_REGULAR);
    file_entry_array_push(file_entry_array, entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is("%s\n", "-rw-r--r-- 2 bob developers 1024 Dec 12 12:30 file"));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_columns_when_columns_overrides_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    ioctl_mock_setup_columns(80);
    const char *args[] = { "-lC", NULL };
    get_parsed_arguments_result(1, args);

    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create("a", NULL, NULL));
    file_entry_array_push(entries, file_entry_create("b", NULL, NULL));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is("a  b\n"));
    CU_ASSERT(verify_that_no_error_was_printed());

    render_context_destroy(&context);
    file_entry_array_destroy(&entries);
}

static void should_render_entries_in_long_format_aligned(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("alpha"),
        MOCK_FILE("beta"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "alpha", "beta", NULL };
    get_parsed_arguments_result(3, args);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    const t_date modification_date = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    t_file_entry *first_entry = file_entry_create("alpha", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = "alice", .group = "staff", .size = 10,
        .modification_date = modification_date
    });
    t_file_entry *second_entry = file_entry_create("beta", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 12,
        .author = "longer-author", .group = "longer-group", .size = 124,
        .modification_date = modification_date
    });

    file_entry_array_push(file_entry_array, first_entry);
    file_entry_array_push(file_entry_array, second_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "----------  1 alice         staff         10 Jan  1 00:00 alpha",
        "---------- 12 longer-author longer-group 124 Jan  1 00:00 beta"
    ));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_missing_author_and_group_as_question_marks(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("missing-author"),
        MOCK_FILE("missing-group"),
        MOCK_FILE("valid"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "missing-author", "missing-group", "valid", NULL };
    get_parsed_arguments_result(4, args);
    const t_date modification_date = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create("missing-author", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = NULL, .group = "g", .size = 1,
        .modification_date = modification_date
    }));
    file_entry_array_push(entries, file_entry_create("missing-group", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = "a", .group = NULL, .size = 1,
        .modification_date = modification_date
    }));
    file_entry_array_push(entries, file_entry_create("valid", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = "long-author", .group = "long-group", .size = 1,
        .modification_date = modification_date
    }));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n",
        "---------- 1 ?           g          1 Jan  1 00:00 missing-author",
        "---------- 1 a           ?          1 Jan  1 00:00 missing-group",
        "---------- 1 long-author long-group 1 Jan  1 00:00 valid"));

    file_entry_array_destroy(&entries);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_one_failed_entry_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("broken"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "broken", NULL };
    get_parsed_arguments_result(2, args);
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, create_failed_entry("broken", "target"));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n", "?--------- ? ? ? ? ? broken"
    ));

    file_entry_array_destroy(&entries);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_align_one_failed_entry_with_successful_entries_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("broken"),
        MOCK_FILE("valid"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "broken", "valid", NULL };
    get_parsed_arguments_result(3, args);
    const t_date modification_date = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    t_file_entry_array *entries = file_entry_array_create();
    t_file_entry *valid_entry = file_entry_create("valid", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 12,
        .author = "long-author", .group = "long-group", .size = 124,
        .modification_date = modification_date
    });
    file_entry_array_push(entries, create_failed_entry("broken", NULL));
    file_entry_array_push(entries, valid_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "?---------  ? ?           ?            ? ?            broken",
        "---------- 12 long-author long-group 124 Jan  1 00:00 valid"));

    file_entry_array_destroy(&entries);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_align_multiple_failed_entries_with_successful_entries_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("valid"),
        MOCK_FILE("broken-one"),
        MOCK_FILE("broken-two"),
        MOCK_FILE("broken-three"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = {
        "-l", "valid", "broken-one", "broken-two", "broken-three", NULL
    };
    get_parsed_arguments_result(5, args);
    const t_date modification_date = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    t_file_entry_array *entries = file_entry_array_create();
    t_file_entry *valid_entry = file_entry_create("valid", NULL, &(t_file_metadata){
        .type = FILE_TYPE_CHARDEVICE, .permissions = PERM_NONE, .link_count = 123,
        .author = "long-author", .group = "long-group", .size = 124,
        .modification_date = modification_date,
        .device = (t_device){ .major = 123, .minor = 789 }
    });
    file_entry_array_push(entries, valid_entry);
    file_entry_array_push(entries, create_failed_entry("broken-one", NULL));
    file_entry_array_push(entries, create_failed_entry("broken-two", NULL));
    file_entry_array_push(entries, create_failed_entry("broken-three", NULL));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n%s\n",
        "c--------- 123 long-author long-group 123, 789 Jan  1 00:00 valid",
        "?---------   ? ?           ?                 ? ?            broken-one",
        "?---------   ? ?           ?                 ? ?            broken-two",
        "?---------   ? ?           ?                 ? ?            broken-three"));

    file_entry_array_destroy(&entries);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_directory_prefix_and_aligned_long_format_entries(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "dir", NULL };
    get_parsed_arguments_result(2, args);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    const t_date january_first = {
        .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0)
    };
    const t_date february_twelfth = {
        .timestamp = vfs_mock_make_timestamp(12, 2, 2100, 9, 5, 0)
    };
    const t_date march_ninth = {
        .timestamp = vfs_mock_make_timestamp(9, 3, 2100, 23, 59, 0)
    };
    const t_date april_thirtieth = {
        .timestamp = vfs_mock_make_timestamp(30, 4, 2100, 10, 7, 0)
    };
    const t_date may_third = {
        .timestamp = vfs_mock_make_timestamp(3, 5, 2100, 1, 2, 0)
    };
    const t_date june_twenty_first = {
        .timestamp = vfs_mock_make_timestamp(21, 6, 2100, 12, 34, 0)
    };
    const t_date old_december_thirty_first = {
        .timestamp = vfs_mock_make_timestamp(31, 12, 1969, 0, 0, 0)
    };
    t_file_entry *regular_entry = file_entry_create("regular", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE |
                                                   PERM_GROUP_READ | PERM_OTHER_READ, .link_count = 1,
        .author = "a", .group = "g", .size = 10,
        .modification_date = january_first,
        .blocks = 1
    });
    t_file_entry *directory_entry = file_entry_create("directory", NULL, &(t_file_metadata){
        .type = FILE_TYPE_DIRECTORY, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE |
                                                     PERM_OWNER_EXECUTE | PERM_GROUP_READ |
                                                     PERM_GROUP_EXECUTE |
                                                     PERM_OTHER_READ | PERM_OTHER_EXECUTE, .link_count = 12,
        .author = "long-author", .group = "long-group", .size = 124,
        .modification_date = february_twelfth,
        .blocks = 2
    });
    t_file_entry *char_device_entry = file_entry_create("char-device", NULL, &(t_file_metadata){
        .type = FILE_TYPE_CHARDEVICE, .permissions = PERM_OWNER_READ | PERM_OWNER_EXECUTE |
                                                       PERM_SETUID, .link_count = 3,
        .author = "alice", .group = "ops", .size = 0,
        .modification_date = march_ninth,
        .blocks = 3,
        .device = (t_device){ .major = 123, .minor = 4 }
    });
    t_file_entry *block_device_entry = file_entry_create("block-device", NULL, &(t_file_metadata){
        .type = FILE_TYPE_BLOCKDEVICE, .permissions = PERM_STICKY, .link_count = 4,
        .author = "device-user", .group = "device-group", .size = 0,
        .modification_date = april_thirtieth,
        .blocks = 4,
        .device = (t_device){ .major = 1, .minor = 12 }
    });
    t_file_entry *fifo_entry = file_entry_create("fifo", NULL, &(t_file_metadata){
        .type = FILE_TYPE_FIFO, .permissions = PERM_GROUP_WRITE | PERM_SETGID, .link_count = 5,
        .author = "bob", .group = "staff", .size = 8,
        .modification_date = may_third,
        .blocks = 5
    });
    t_file_entry *symlink_entry = file_entry_create("symlink", NULL, &(t_file_metadata){
        .type = FILE_TYPE_SYMLINK, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE |
                                                   PERM_OWNER_EXECUTE | PERM_SETUID |
                                                   PERM_GROUP_READ | PERM_GROUP_EXECUTE |
                                                   PERM_SETGID | PERM_OTHER_READ |
                                                   PERM_OTHER_EXECUTE | PERM_STICKY, .link_count = 6,
        .author = "symlink-owner", .group = "users", .size = 6,
        .modification_date = june_twenty_first,
        .blocks = 6
    });
    t_file_entry *socket_entry = file_entry_create("socket", NULL, &(t_file_metadata){
        .type = FILE_TYPE_SOCKET, .permissions = PERM_SETUID | PERM_STICKY |
                                                  PERM_OTHER_EXECUTE, .link_count = 7,
        .author = "x", .group = "g", .size = 0,
        .modification_date = old_december_thirty_first,
        .blocks = 7
    });

    file_entry_set_link_target(symlink_entry, "regular");
    file_entry_array_push(file_entry_array, regular_entry);
    file_entry_array_push(file_entry_array, directory_entry);
    file_entry_array_push(file_entry_array, char_device_entry);
    file_entry_array_push(file_entry_array, block_device_entry);
    file_entry_array_push(file_entry_array, fifo_entry);
    file_entry_array_push(file_entry_array, symlink_entry);
    file_entry_array_push(file_entry_array, socket_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_directory(context, "dir", file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n%s\n%s\n%s\n%s\n%s\n",
        "total 14",
        "-rw-r--r--  1 a             g                10 Jan  1 00:00 regular",
        "drwxr-xr-x 12 long-author   long-group      124 Feb 12 09:05 directory",
        "cr-s------  3 alice         ops          123, 4 Mar  9 23:59 char-device",
        "b--------T  4 device-user   device-group  1, 12 Apr 30 10:07 block-device",
        "p----wS---  5 bob           staff             8 May  3 01:02 fifo",
        "lrwsr-sr-t  6 symlink-owner users             6 Jun 21 12:34 symlink -> regular",
        "s--S-----t  7 x             g                 0 Dec 31  1969 socket"));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_entries_with_setuid_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", NULL };
    get_parsed_arguments_result(2, args);

    const t_permissions permissions = PERM_SETUID | PERM_OWNER_EXECUTE;
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    file_entry_array_push(file_entry_array, file_entry_create("file2", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_SETUID, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "---s------ 1 user group 1 Jan  1 00:00 file",
        "---S------ 1 user group 1 Jan  1 00:00 file2"
    ));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_entries_with_setgid_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", NULL };
    get_parsed_arguments_result(2, args);

    const t_permissions permissions = PERM_SETGID | PERM_GROUP_EXECUTE;
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    file_entry_array_push(file_entry_array, file_entry_create("file2", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_SETGID, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "------s--- 1 user group 1 Jan  1 00:00 file",
        "------S--- 1 user group 1 Jan  1 00:00 file2"
    ));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_entries_with_sticky_bit_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_FILE("file2"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", NULL };
    get_parsed_arguments_result(2, args);

    const t_permissions permissions = PERM_STICKY | PERM_OTHER_EXECUTE;
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    file_entry_array_push(file_entry_array, file_entry_create("file2", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_STICKY, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    }));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "---------t 1 user group 1 Jan  1 00:00 file",
        "---------T 1 user group 1 Jan  1 00:00 file2"
    ));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_acl_markers_for_all_entries_when_any_entry_has_acl(void)
{
    const t_permissions permissions = PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ
        | PERM_OTHER_READ;
    t_file_entry_array *entries = file_entry_array_create();
    t_file_entry *none_entry = file_entry_create("none", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    });
    t_file_entry *unknown_entry = file_entry_create("unknown", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) },
        .acl_type = FILE_ACL_UNKNOWN
    });
    t_file_entry *selinux_entry = file_entry_create("selinux", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) },
        .acl_type = FILE_ACL_SELINUX_ONLY
    });
    t_file_entry *acl_entry = file_entry_create("acl", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = permissions, .link_count = 1,
        .author = "user", .group = "group", .size = 1,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) },
        .acl_type = FILE_ACL_REAL
    });
    file_entry_array_push(entries, none_entry);
    file_entry_array_push(entries, unknown_entry);
    file_entry_array_push(entries, selinux_entry);
    file_entry_array_push(entries, acl_entry);

    const char *args[] = { "-l", "none", NULL };
    get_parsed_arguments_result(2, args);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n%s\n",
        "-rw-r--r--  1 user group 1 Jan  1 00:00 none",
        "-rw-r--r--? 1 user group 1 Jan  1 00:00 unknown",
        "-rw-r--r--. 1 user group 1 Jan  1 00:00 selinux",
        "-rw-r--r--+ 1 user group 1 Jan  1 00:00 acl"));

    file_entry_array_destroy(&entries);
    render_context_destroy(&context);
}

static void should_render_char_and_block_devices_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("regular-file"),
        MOCK_CHAR_DEVICE("char-device"),
        MOCK_BLOCK_DEVICE("block-device"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "regular-file", "char-device", "block-device", NULL };
    get_parsed_arguments_result(4, args);
    t_file_entry_array *file_entry_array = file_entry_array_create();
    t_file_entry *regular_entry = file_entry_create("regular-file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_NONE, .link_count = 1,
        .author = "user", .group = "group", .size = 1024,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) }
    });
    t_file_entry *char_device_entry = file_entry_create("char-device", NULL, &(t_file_metadata){
        .type = FILE_TYPE_CHARDEVICE, .permissions = PERM_NONE, .link_count = 1,
        .author = "user", .group = "group", .size = 1024,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) },
        .device = (t_device){ .major = 12, .minor = 34 }
    });
    t_file_entry *block_device_entry = file_entry_create("block-device", NULL, &(t_file_metadata){
        .type = FILE_TYPE_BLOCKDEVICE, .permissions = PERM_NONE, .link_count = 1,
        .author = "user", .group = "group", .size = 2048,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(1, 1, 2100, 0, 0, 0) },
        .device = (t_device){ .major = 56, .minor = 78 }
    });
    file_entry_array_push(file_entry_array, regular_entry);
    file_entry_array_push(file_entry_array, char_device_entry);
    file_entry_array_push(file_entry_array, block_device_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n%s\n",
        "---------- 1 user group   1024 Jan  1 00:00 regular-file",
        "c--------- 1 user group 12, 34 Jan  1 00:00 char-device",
        "b--------- 1 user group 56, 78 Jan  1 00:00 block-device"
    ));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_an_old_modification_file_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", NULL };
    get_parsed_arguments_result(2, args);

    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_OTHER_READ, .link_count = 2,
        .author = "bob", .group = "developers", .size = 1024,
        .modification_date = (t_date){ .timestamp = vfs_mock_make_timestamp(12, 12, 2025, 12, 30, 0) }
    }));
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is("%s\n", "-rw-r--r-- 2 bob developers 1024 Dec 12  2025 file"));

    file_entry_array_destroy(&file_entry_array);
    render_context_destroy(&context);
    parsed_arguments_destroy(&parsed_arguments);
}

static void should_render_a_symlink_name_with_its_target_in_long_format(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_SYMLINK("link", "file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *args[] = { "-l", "file", "link", NULL };
    get_parsed_arguments_result(3, args);

    const t_date modification_date = {
        .timestamp = vfs_mock_make_timestamp(12, 12, 2100, 12, 30, 0)
    };
    t_file_entry_array *file_entry_array = file_entry_array_create();
    file_entry_array_push(file_entry_array, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_OTHER_READ, .link_count = 2,
        .author = "bob", .group = "developers", .size = 6,
        .modification_date = modification_date
    }));
    t_file_entry *symlink_entry = file_entry_create("link", NULL, &(t_file_metadata){
        .type = FILE_TYPE_SYMLINK, .permissions = PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE |
                                                   PERM_GROUP_READ | PERM_GROUP_WRITE | PERM_GROUP_EXECUTE |
                                                   PERM_OTHER_READ | PERM_OTHER_WRITE | PERM_OTHER_EXECUTE, .link_count = 1,
        .author = "bob", .group = "developers", .size = 8,
        .modification_date = modification_date
    });
    file_entry_set_link_target(symlink_entry, "file");
    file_entry_array_push(file_entry_array, symlink_entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, file_entry_array);

    CU_ASSERT(verify_that_the_output_printed_is(
        "%s\n%s\n",
        "-rw-r--r-- 2 bob developers 6 Dec 12 12:30 file",
        "lrwxrwxrwx 1 bob developers 8 Dec 12 12:30 link -> file"));

    file_entry_array_destroy(&file_entry_array);
    parsed_arguments_destroy(&parsed_arguments);
    render_context_destroy(&context);
}

static void should_render_access_date_in_long_format_with_u(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_AUTHOR("alice"), MOCK_GROUP("staff"),
            MOCK_ACCESS_TIME(1, 1, 2002, 0, 0, 0), MOCK_MODIFICATION_TIME(2, 2, 2004, 0, 0, 0)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    const char *args[] = { "-lu", "file", NULL };
    get_parsed_arguments_result(2, args);

    t_file_stats *stats = file_stats_retrieve("file", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_entry *entry = file_entry_create("file", NULL, file_stats_get_metadata(stats));
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, entry);
    t_render_context *context = render_context_create(parsed_arguments);

    render_entries(context, entries);

    CU_ASSERT(verify_that_the_output_printed_is("-rw-r--r-- 1 alice staff 1024 Jan  1  2002 file\n"));
    CU_ASSERT(verify_that_no_error_was_printed());

    render_context_destroy(&context);
    file_entry_array_destroy(&entries);
    file_stats_destroy(&stats);
}

static void should_skip_padding_after_an_incomplete_row(void)
{
    const char *args[] = { "-C", NULL };
    const char *names[] = { "a", "b", "c", "d", "e", NULL };
    t_file_entry_array *entries = file_entry_array_create();

    MOCK_STDOUT_IS_TTY();
    MOCK_TERMINAL_COLUMNS(9);
    get_parsed_arguments_result(1, args);
    for (size_t i = 0; names[i] != NULL; i++)
        file_entry_array_push(entries, file_entry_create(names[i], NULL, NULL));

    multi_column_strategy(parsed_arguments, entries);

    CU_ASSERT(verify_that_the_output_printed_is("a  c  e\nb  d\n"));
    file_entry_array_destroy(&entries);
}

static void should_render_every_month_in_long_format(void)
{
    const char *months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun",
        "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };
    const char *args[] = { "-l", NULL };
    get_parsed_arguments_result(1, args);
    for (int month = 1; month <= 12; month++)
    {
        const t_file_metadata metadata = {
            .type = FILE_TYPE_REGULAR,
            .link_count = 1,
            .author = "user",
            .group = "group",
            .modification_date = {
                .timestamp = vfs_mock_make_timestamp(1, month, 2000, 12, 0, 0)
            }
        };
        t_file_entry_array *entries = file_entry_array_create();
        file_entry_array_push(entries, file_entry_create("file", NULL, &metadata));
        reset_printing_buffer();

        long_format_strategy(parsed_arguments, entries);

        CU_ASSERT(verify_that_the_output_printed_is(
            "---------- 1 user group 0 %s  1  2000 file\n", months[month - 1]));
        file_entry_array_destroy(&entries);
    }
}

static void should_print_nothing_for_missing_or_empty_column_entries(void)
{
    t_file_entry_array *entries = file_entry_array_create();
    multi_column_strategy(NULL, NULL);
    multi_column_strategy(NULL, entries);
    render_colors_print_name(NULL, NULL, NAME_ONLY);
    CU_ASSERT(verify_that_no_output_was_printed());
    file_entry_array_destroy(&entries);
}

static void should_keep_overwide_colored_names_intact_on_separate_lines(void)
{
    MOCK_STDOUT_IS_TTY();
    MOCK_TERMINAL_COLUMNS(4);
    get_parsed_arguments_result(1, (const char *[]){ "--color", NULL });
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create("archive.zip", NULL,
        &(t_file_metadata){ .type = FILE_TYPE_REGULAR }));
    file_entry_array_push(entries, file_entry_create("b", NULL, NULL));

    multi_column_strategy(parsed_arguments, entries);
    CU_ASSERT(verify_that_the_output_printed_is("\033[01;31marchive.zip\033[0m\nb\n"));
    CU_ASSERT(verify_that_no_error_was_printed());
    file_entry_array_destroy(&entries);
}

static void should_use_the_default_width_when_terminal_size_is_unavailable(void)
{
    const char *wide = "123456789012345678901234567890123456789";
    MOCK_STDOUT_IS_TTY();
    ioctl_mock_fail();
    get_parsed_arguments_result(0, (const char *[]){ NULL });
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create(wide, NULL, NULL));
    file_entry_array_push(entries, file_entry_create("b", NULL, NULL));
    file_entry_array_push(entries, file_entry_create(wide, NULL, NULL));
    file_entry_array_push(entries, file_entry_create("d", NULL, NULL));

    multi_column_strategy(parsed_arguments, entries);
    CU_ASSERT(verify_that_the_output_printed_is("%s  %s\nb%40sd\n", wide, wide, ""));
    CU_ASSERT(verify_that_no_error_was_printed());
    file_entry_array_destroy(&entries);
}

static void should_prefer_special_modes_and_execute_permissions_over_suffix_colors(void)
{
    const struct {
        const char *name;
        t_permissions permissions;
        const char *expected;
    } cases[] = {
        { "both.zip", PERM_SETUID | PERM_SETGID, "\033[37;41mboth.zip\033[0m" },
        { "group.jpg", PERM_SETGID | PERM_GROUP_EXECUTE, "\033[30;43mgroup.jpg\033[0m" },
        { "run.gz", PERM_GROUP_EXECUTE, "\033[01;32mrun.gz\033[0m" },
        { "run.mp3", PERM_OTHER_EXECUTE, "\033[01;32mrun.mp3\033[0m" },
        { "notes.zip.txt", PERM_NONE, "notes.zip.txt" }
    };
    get_parsed_arguments_result(1, (const char *[]){ "--color", NULL });
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        reset_printing_buffer();
        t_file_entry *entry = file_entry_create(cases[i].name, NULL, &(t_file_metadata){
            .type = FILE_TYPE_REGULAR, .permissions = cases[i].permissions
        });
        render_colors_print_name(parsed_arguments, entry, NAME_ONLY);
        CU_ASSERT(verify_that_the_output_printed_is("%s", cases[i].expected));
        file_entry_destroy(&entry);
    }
}

static void should_switch_from_year_to_clock_at_the_recent_date_boundary(void)
{
    const time_t cutoff = vfs_mock_make_timestamp(1, 7, 2026, 12, 0, 0);
    t_file_entry_array *entries = file_entry_array_create();
    t_file_metadata metadata = {
        .type = FILE_TYPE_REGULAR, .link_count = 1, .author = "alice", .group = "staff",
        .modification_date.timestamp = cutoff - 1
    };
    file_entry_array_push(entries, file_entry_create("before", NULL, &metadata));
    metadata.modification_date.timestamp = cutoff;
    file_entry_array_push(entries, file_entry_create("at", NULL, &metadata));

    long_format_strategy(NULL, entries);
    CU_ASSERT(verify_that_the_output_printed_is(
        "---------- 1 alice staff 0 Jul  1  2026 before\n"
        "---------- 1 alice staff 0 Jul  1 12:00 at\n"));
    file_entry_array_destroy(&entries);
}

static void should_mark_an_unrepresentable_month_and_keep_the_file_visible(void)
{
    t_file_entry_array *entries = file_entry_array_create();
    file_entry_array_push(entries, file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_REGULAR, .link_count = 1, .author = "alice", .group = "staff",
        .size = 42, .modification_date.timestamp = INT64_MAX
    }));

    long_format_strategy(NULL, entries);
    CU_ASSERT_TRUE(output_contains("alice staff 42 ? "));
    CU_ASSERT_TRUE(output_contains(" file\n"));
    file_entry_array_destroy(&entries);
}

static void should_color_a_link_target_by_its_own_suffix(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_SYMLINK("alias.zip", "photo.png"),
        MOCK_FILE("photo.png"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(tree);
    get_parsed_arguments_result(1, (const char *[]){ "--color", NULL });
    t_file_entry *link = file_entry_create("alias.zip", NULL, &(t_file_metadata){
        .type = FILE_TYPE_SYMLINK, .link_target = "photo.png"
    });

    render_colors_print_name(parsed_arguments, link, NAME_WITH_LINK_TARGET);
    CU_ASSERT(verify_that_the_output_printed_is(
        "\033[01;36malias.zip\033[0m -> \033[01;35mphoto.png\033[0m"));
    file_entry_destroy(&link);
}

void register_renderer_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, test_setup, test_teardown);

    if (suite != NULL)
    {
        CU_add_test(suite, "mark an unrepresentable month and keep the file visible", should_mark_an_unrepresentable_month_and_keep_the_file_visible);
        CU_add_test(suite, "color a link target by its own suffix", should_color_a_link_target_by_its_own_suffix);
        CU_add_test(suite, "switch from year to clock at the recent date boundary", should_switch_from_year_to_clock_at_the_recent_date_boundary);
        CU_add_test(suite, "print nothing for missing or empty column entries", should_print_nothing_for_missing_or_empty_column_entries);
        CU_add_test(suite, "keep overwide colored names intact on separate lines", should_keep_overwide_colored_names_intact_on_separate_lines);
        CU_add_test(suite, "use the default width when terminal size is unavailable", should_use_the_default_width_when_terminal_size_is_unavailable);
        CU_add_test(suite, "prefer special modes and execute permissions over suffix colors", should_prefer_special_modes_and_execute_permissions_over_suffix_colors);
        CU_add_test(suite, "incomplete row padding", should_skip_padding_after_an_incomplete_row);
        CU_add_test(suite, "long format month abbreviations", should_render_every_month_in_long_format);
        CU_add_test(suite, "should_render_access_date_in_long_format_with_u", should_render_access_date_in_long_format_with_u);
        CU_add_test(suite, "should_print_single_column_entries_when_the_strategy_is_called_directly", should_print_single_column_entries_when_the_strategy_is_called_directly);
        CU_add_test(suite, "should_apply_extension_and_executable_colors", should_apply_extension_and_executable_colors);
        CU_add_test(suite, "resolve colored link by path once", should_resolve_a_colored_link_once_even_when_hiding_the_target);
        CU_add_test(suite, "plain link target needs no lookup", should_print_a_plain_link_target_without_following_it);
        CU_add_test(suite, "should_color_symlinks_and_their_targets_and_mark_broken_links", should_color_symlinks_and_their_targets_and_mark_broken_links);
        CU_add_test(suite, "should_leave_single_column_directory_prefix_empty", should_leave_single_column_directory_prefix_empty);
        CU_add_test(suite, "should_print_entries_column_by_column_within_the_terminal_width", should_print_entries_column_by_column_within_the_terminal_width);
        CU_add_test(suite, "should_account_for_different_column_widths_when_selecting_a_layout", should_account_for_different_column_widths_when_selecting_a_layout);
        CU_add_test(suite, "should_print_the_long_format_block_total_when_the_strategy_is_called_directly", should_print_the_long_format_block_total_when_the_strategy_is_called_directly);
        CU_add_test(suite, "should_render_successful_and_failed_entries_when_long_format_strategy_is_called_directly", should_render_successful_and_failed_entries_when_long_format_strategy_is_called_directly);
        CU_add_test(suite, "should_create_a_context", should_create_a_context);
        CU_add_test(suite, "should_return_NULL_when_creating_a_context_if_null_parsed_args_are_specified", should_return_NULL_when_creating_a_context_if_null_parsed_args_are_specified);
        CU_add_test(suite, "should_destroy_a_context", should_destroy_a_context);
        CU_add_test(suite, "should_not_fail_to_destroy_a_context_when_a_null_pointer_is_passed", should_not_fail_to_destroy_a_context_when_a_null_pointer_is_passed);
        CU_add_test(suite, "should_not_fail_to_destroy_a_context_when_an_already_null_context_is_passed", should_not_fail_to_destroy_a_context_when_an_already_null_context_is_passed);
        CU_add_test(suite, "should_not_render_anything_if_the_context_is_null", should_not_render_anything_if_the_context_is_null);
        CU_add_test(suite, "should_not_render_anything_if_the_file_entry_array_is_null", should_not_render_anything_if_the_file_entry_array_is_null);
        CU_add_test(suite, "should_render_the_name_of_the_entry_with_a_file_entry_array_of_one_element", should_render_the_name_of_the_entry_with_a_file_entry_array_of_one_element);
        CU_add_test(suite, "should_render_the_name_of_every_entry_with_a_file_entry_array_of_various_elements_separated_by_new_lines", should_render_the_name_of_every_entry_with_a_file_entry_array_of_various_elements_separated_by_new_lines);
        CU_add_test(suite, "should_not_render_a_directory_if_a_NULL_context_is_provided", should_not_render_a_directory_if_a_NULL_context_is_provided);
        CU_add_test(suite, "should_not_render_a_directory_if_a_NULL_directory_header_is_provided", should_not_render_a_directory_if_a_NULL_directory_header_is_provided);
        CU_add_test(suite, "should_not_render_a_directory_if_an_empty_directory_header_is_provided", should_not_render_a_directory_if_an_empty_directory_header_is_provided);
        CU_add_test(suite, "should_not_render_a_directory_if_a_NULL_file_entry_array_is_provided", should_not_render_a_directory_if_a_NULL_file_entry_array_is_provided);
        CU_add_test(suite, "should_not_render_a_dir_header_if_its_not_needed", should_not_render_a_dir_header_if_its_not_needed);
        CU_add_test(suite, "should_not_render_a_leading_dir_header_newline_if_its_the_first_render", should_not_render_a_leading_dir_header_newline_if_its_the_first_render);
        CU_add_test(suite, "should_render_a_leading_dir_header_newline_if_its_not_first_render", should_render_a_leading_dir_header_newline_if_its_not_first_render);
        CU_add_test(suite, "should_render_a_dir_header_if_the_recursive_option_was_specified", should_render_a_dir_header_if_the_recursive_option_was_specified);
        CU_add_test(suite, "should_not_render_the_types_separator_if_NULL_context_is_passed", should_not_render_the_types_separator_if_NULL_context_is_passed);
        CU_add_test(suite, "should_render_the_types_separator_if_has_at_least_one_non_dir_and_one_dir", should_render_the_types_separator_if_has_at_least_one_non_dir_and_one_dir);
        CU_add_test(suite, "should_not_render_the_types_separator_if_doesnt_have_at_least_one_non_dir_and_one_dir", should_not_render_the_types_separator_if_doesnt_have_at_least_one_non_dir_and_one_dir);
        CU_add_test(suite, "should_render_one_entry_with_long_format", should_render_one_entry_with_long_format);
        CU_add_test(suite, "should_render_columns_when_columns_overrides_long_format", should_render_columns_when_columns_overrides_long_format);
        CU_add_test(suite, "should_render_entries_in_long_format_aligned", should_render_entries_in_long_format_aligned);
        CU_add_test(suite, "should_render_missing_author_and_group_as_question_marks", should_render_missing_author_and_group_as_question_marks);
        CU_add_test(suite, "should_render_one_failed_entry_in_long_format", should_render_one_failed_entry_in_long_format);
        CU_add_test(suite, "should_align_one_failed_entry_with_successful_entries_in_long_format", should_align_one_failed_entry_with_successful_entries_in_long_format);
        CU_add_test(suite, "should_align_multiple_failed_entries_with_successful_entries_in_long_format", should_align_multiple_failed_entries_with_successful_entries_in_long_format);
        CU_add_test(suite, "should_render_directory_prefix_and_aligned_long_format_entries", should_render_directory_prefix_and_aligned_long_format_entries);
        CU_add_test(suite, "should_render_entries_with_setuid_in_long_format", should_render_entries_with_setuid_in_long_format);
        CU_add_test(suite, "should_render_entries_with_setgid_in_long_format", should_render_entries_with_setgid_in_long_format);
        CU_add_test(suite, "should_render_entries_with_sticky_bit_in_long_format", should_render_entries_with_sticky_bit_in_long_format);
        CU_add_test(suite, "should_render_acl_markers_for_all_entries_when_any_entry_has_acl", should_render_acl_markers_for_all_entries_when_any_entry_has_acl);
        CU_add_test(suite, "should_render_char_and_block_devices_in_long_format", should_render_char_and_block_devices_in_long_format);
        CU_add_test(suite, "should_render_an_old_modification_file_in_long_format", should_render_an_old_modification_file_in_long_format);
        CU_add_test(suite, "should_render_a_symlink_name_with_its_target_in_long_format", should_render_a_symlink_name_with_its_target_in_long_format);
    }
}
