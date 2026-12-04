#include "suites.h"
#include "CUnit/CUnit.h"
#include "CUnit/Basic.h"
#include "file_entry_array.h"
#include "file_stats.h"
#include "mocks.h"
#include "parsed_arguments.h"

#define SUITE_NAME "file_entry"
#define DEFAULT_NAME "default"
#define DEFAULT_TYPE FILE_TYPE_UNKNOWN
#define ACL_TYPE_CASE_COUNT 4

static t_file_entry *entry_sut;
static t_file_entry_array *array_sut;

static void replace_fixture_metadata(t_file_entry **entry, const t_file_metadata *metadata)
{
    t_file_entry *replacement = file_entry_create(file_entry_get_name(*entry), NULL, metadata);
    file_entry_set_link_target(replacement, file_entry_get_link_target(*entry));
    file_entry_destroy(entry);
    *entry = replacement;
}

static void test_setup(void)
{
    reset_printing_buffer();
    vfs_mock_reset();
    entry_sut = file_entry_create(DEFAULT_NAME, NULL, NULL);
    array_sut = file_entry_array_create();
}

static void test_teardown(void)
{
    file_entry_destroy(&entry_sut);
    file_entry_array_destroy(&array_sut);
}

static void assert_file_entry_array_is_null(const t_file_entry_array *file_entry_array)
{
    CU_ASSERT_PTR_NULL(file_entry_array);
}

static void should_create_file_entry_correctly(void)
{
    CU_ASSERT_PTR_NOT_NULL(entry_sut);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(entry_sut), DEFAULT_NAME);
    CU_ASSERT_EQUAL(file_entry_get_type(entry_sut), DEFAULT_TYPE);
}

static void should_create_a_file_entry_from_stats(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_CHAR_DEVICE_WITH_STATS("device",
            MOCK_BLOCKS(17),
            MOCK_HARDLINK_COUNT(3),
            MOCK_AUTHOR("alice"),
            MOCK_GROUP("developers"),
            MOCK_SIZE(12345),
            MOCK_DEVICE(12, 34),
            MOCK_ACCESS_TIME(3, 5, 2023, 9, 8, 7),
            .stats.st_atim.tv_nsec = 123,
            .stats.st_mtim.tv_nsec = 456,
            MOCK_MODIFICATION_TIME(12, 10, 2024, 14, 10, 42)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("device", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    t_file_entry *entry = file_entry_create("entry", NULL, file_stats_get_metadata(stats));
    const t_date modification_date = file_entry_get_modification_date(entry);
    const t_date access_date = file_entry_get_access_date(entry);
    const t_device device = file_entry_get_device(entry);

    CU_ASSERT_PTR_NOT_NULL(entry);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(entry), "entry");
    CU_ASSERT_EQUAL(file_entry_get_blocks(entry), 17);
    CU_ASSERT_EQUAL(file_entry_get_permissions(entry),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_GROUP_WRITE);
    CU_ASSERT_EQUAL(file_entry_get_type(entry), FILE_TYPE_CHARDEVICE);
    CU_ASSERT_EQUAL(file_entry_get_link_count(entry), 3);
    CU_ASSERT_PTR_NULL(file_entry_get_author(entry));
    CU_ASSERT_PTR_NULL(file_entry_get_group(entry));
    CU_ASSERT_EQUAL(file_entry_get_size(entry), 12345);
    CU_ASSERT_EQUAL(device.major, 12);
    CU_ASSERT_EQUAL(device.minor, 34);
    CU_ASSERT_EQUAL(modification_date.timestamp, vfs_mock_make_timestamp(12, 10, 2024, 14, 10, 42));
    CU_ASSERT_EQUAL(modification_date.month, 0);
    CU_ASSERT_EQUAL(modification_date.nanoseconds, 456);
    CU_ASSERT_EQUAL(access_date.timestamp, vfs_mock_make_timestamp(3, 5, 2023, 9, 8, 7));
    CU_ASSERT_EQUAL(access_date.nanoseconds, 123);
    CU_ASSERT_PTR_NULL(file_entry_get_link_target(entry));
    CU_ASSERT(verify_that_no_error_was_printed());

    file_entry_destroy(&entry);
    file_stats_destroy(&stats);
}

static void should_copy_acl_type_from_stats_to_file_entry(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_REAL_ACL("file_with_acl"),
        MOCK_NULL_TERMINATOR()
    };

    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("file_with_acl", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_entry *entry = file_entry_create("file_with_acl", NULL, file_stats_get_metadata(stats));

    CU_ASSERT_EQUAL(file_stats_get_acl_type(stats), FILE_ACL_REAL);
    CU_ASSERT_EQUAL(file_entry_get_acl_type(entry), FILE_ACL_REAL);
    CU_ASSERT_EQUAL(file_entry_get_acl_type(entry_sut), FILE_ACL_NONE);

    file_entry_destroy(&entry);
    file_stats_destroy(&stats);
}

static void should_set_optional_metadata_from_symlink_stats(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK_WITH_STATS("link", "target",
            MOCK_AUTHOR("alice"),
            MOCK_GROUP("developers")),
        MOCK_FILE("target"),
        MOCK_NULL_TERMINATOR()
    };
    t_file_stats *stats;
    t_file_entry *entry;

    vfs_mock_setup(vfs);
    stats = file_stats_retrieve("link", KEEP_SYMLINK, METADATA_WITH_OWNER);
    entry = file_entry_create("link", NULL, file_stats_get_metadata(stats));

    file_stats_destroy(&stats);

    CU_ASSERT_STRING_EQUAL(file_entry_get_author(entry), "alice");
    CU_ASSERT_STRING_EQUAL(file_entry_get_group(entry), "developers");
    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry), "target");
    CU_ASSERT(verify_that_no_error_was_printed());

    file_entry_destroy(&entry);
}

static void should_create_an_invalid_entry_when_stats_are_missing(void)
{
    t_file_entry *entry = file_entry_create("missing", NULL, NULL);

    CU_ASSERT_PTR_NOT_NULL_FATAL(entry);
    CU_ASSERT_FALSE(file_entry_is_valid(entry));
    CU_ASSERT_PTR_NULL(file_entry_get_author(entry));
    CU_ASSERT_PTR_NULL(file_entry_get_group(entry));
    CU_ASSERT_PTR_NULL(file_entry_get_link_target(entry));
    file_entry_destroy(&entry);
}

static void should_not_retrieve_the_link_target_when_creating_a_file_entry_from_symlink_stats(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_READ_SYM_LINK_ERROR(EINVAL, "link", "target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("link", KEEP_SYMLINK, METADATA_BASIC);

    t_file_entry *entry = file_entry_create("link", NULL, file_stats_get_metadata(stats));

    CU_ASSERT_PTR_NOT_NULL(entry);
    CU_ASSERT_EQUAL(file_entry_get_type(entry), FILE_TYPE_SYMLINK);
    CU_ASSERT_PTR_NULL(file_entry_get_link_target(entry));
    CU_ASSERT(verify_that_no_error_was_printed());

    file_entry_destroy(&entry);
    file_stats_destroy(&stats);
}

static void should_create_file_entry_array_correctly(void)
{
    CU_ASSERT_PTR_NOT_NULL(array_sut);
    CU_ASSERT_FALSE(file_entry_array_has_acl(array_sut));
}

static void should_track_real_acls_in_a_file_entry_array(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("no_acl"),
        MOCK_LGETXATTR_ERROR(EACCES, "unknown_acl"),
        MOCK_FILE_SELINUX_ACL("selinux_only"),
        MOCK_FILE_REAL_ACL("real_acl"),
        MOCK_NULL_TERMINATOR()
    };
    const char *paths[ACL_TYPE_CASE_COUNT] = { "no_acl", "unknown_acl", "selinux_only", "real_acl" };

    vfs_mock_setup(vfs);
    CU_ASSERT_FALSE(file_entry_array_has_acl(array_sut));
    for (size_t i = 0; i < ACL_TYPE_CASE_COUNT; i++)
    {
        t_file_stats *stats = file_stats_retrieve(paths[i], FOLLOW_DIRECTORY_SYMLINK, METADATA_WITH_OWNER);
        t_file_entry *entry = file_entry_create(paths[i], NULL, file_stats_get_metadata(stats));

        file_entry_array_push(array_sut, entry);
        file_stats_destroy(&stats);
        CU_ASSERT_EQUAL(file_entry_array_has_acl(array_sut), i != 0);
    }
    CU_ASSERT_FALSE(file_entry_array_has_acl(NULL));
}

static void should_fail_to_create_an_entry_if_a_NULL_file_name_is_passed(void)
{
    const t_file_entry *invalid = file_entry_create(NULL, NULL, NULL);

    CU_ASSERT_PTR_NULL(invalid);
}

static void should_fail_to_create_an_entry_if_an_empty_file_name_is_passed(void)
{
    const t_file_entry *invalid = file_entry_create("", NULL, NULL);

    CU_ASSERT_PTR_NULL(invalid);
}

static void should_destroy_file_entry_correctly(void)
{
    file_entry_destroy(&entry_sut);

    CU_ASSERT_PTR_NULL(entry_sut);
}

static void should_destroy_file_entry_array_correctly(void)
{
    file_entry_array_push(array_sut, file_entry_create("entry", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry2", NULL, NULL));

    file_entry_array_destroy(&array_sut);

    assert_file_entry_array_is_null(array_sut);
}

static void should_not_fail_to_destroy_a_file_entry_when_a_null_pointer_is_passed(void)
{
    file_entry_destroy(NULL);
}

static void should_not_fail_to_destroy_a_file_entry_that_is_already_null(void)
{
    t_file_entry *entry = NULL;

    file_entry_destroy(&entry);
}

static void should_not_fail_to_destroy_a_file_entry_array_when_a_null_pointer_is_passed(void)
{
    file_entry_array_destroy(NULL);
}

static void should_not_fail_to_destroy_a_file_entry_array_that_is_already_null(void)
{
    file_entry_array_destroy(&array_sut);
    file_entry_array_destroy(&array_sut);
}

static void should_return_NULL_for_the_entry_name_if_a_NULL_entry_is_passed(void)
{
    const char *entry_name = file_entry_get_name(NULL);

    CU_ASSERT_PTR_NULL(entry_name);
}

static void should_use_the_name_as_the_default_lookup_path(void)
{
    CU_ASSERT_STRING_EQUAL(file_entry_get_path(entry_sut), DEFAULT_NAME);
    CU_ASSERT_PTR_NULL(file_entry_get_path(NULL));
}

static void should_keep_the_display_name_separate_from_the_lookup_path(void)
{
    char name[] = "link";
    char path[] = "dir/link";
    char target[] = "../file";
    const t_file_metadata metadata = {
        .type = FILE_TYPE_SYMLINK,
        .link_target = target
    };
    t_file_entry *entry = file_entry_create(name, path, &metadata);

    name[0] = 'x';
    path[0] = 'x';
    target[0] = 'x';
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(entry), "link");
    CU_ASSERT_EQUAL(file_entry_get_name_length(entry), 4);
    CU_ASSERT_STRING_EQUAL(file_entry_get_path(entry), "dir/link");
    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry), "../file");
    file_entry_destroy(&entry);
}

static void should_return_zero_blocks_when_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_EQUAL(file_entry_get_blocks(NULL), 0);
}

static void should_return_the_entry_blocks_correctly(void)
{
    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 17
    });

    CU_ASSERT_EQUAL(file_entry_get_blocks(entry_sut), 17);
}

static void should_return_no_permissions_when_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_EQUAL(file_entry_get_permissions(NULL), PERM_NONE);
}

static void should_return_the_entry_permissions_correctly(void)
{
    const t_permissions permissions = PERM_OWNER_READ | PERM_GROUP_WRITE;

    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .permissions = permissions
    });

    CU_ASSERT_EQUAL(file_entry_get_permissions(entry_sut), permissions);
}

static void should_return_unknown_for_the_entry_file_type_if_a_NULL_entry_is_passed(void)
{
    const t_file_type file_type = file_entry_get_type(NULL);

    CU_ASSERT_EQUAL(file_type, FILE_TYPE_UNKNOWN);
}

static void should_return_the_entry_file_type_correctly(void)
{
    file_entry_set_type(entry_sut, FILE_TYPE_REGULAR);

    const t_file_type entry_file_type = file_entry_get_type(entry_sut);

    CU_ASSERT_EQUAL(entry_file_type, FILE_TYPE_REGULAR);
}

static void should_not_fail_setting_the_entry_file_type_if_a_NULL_file_entry_is_passed(void)
{
    file_entry_set_type(NULL, FILE_TYPE_REGULAR);
}

static void should_not_set_the_entry_file_type_if_none_file_type_is_passed(void)
{
    file_entry_set_type(entry_sut, FILE_TYPE_NONE);

    const t_file_type file_type = file_entry_get_type(entry_sut);

    CU_ASSERT_EQUAL(file_type, FILE_TYPE_UNKNOWN);
}

static void should_return_zero_link_count_when_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_EQUAL(file_entry_get_link_count(NULL), 0);
}

static void should_return_the_entry_link_count_correctly(void)
{
    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .link_count = 17
    });

    CU_ASSERT_EQUAL(file_entry_get_link_count(entry_sut), 17);
}

static void should_return_NULL_for_the_entry_author_if_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_PTR_NULL(file_entry_get_author(NULL));
}

static void should_return_the_entry_author_correctly(void)
{
    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .author = "alice"
    });

    CU_ASSERT_STRING_EQUAL(file_entry_get_author(entry_sut), "alice");
}

static void should_return_NULL_for_the_entry_group_if_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_PTR_NULL(file_entry_get_group(NULL));
}

static void should_return_the_entry_group_correctly(void)
{
    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .group = "developers"
    });

    CU_ASSERT_STRING_EQUAL(file_entry_get_group(entry_sut), "developers");
}

static void should_return_zero_size_when_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_EQUAL(file_entry_get_size(NULL), 0);
}

static void should_return_the_entry_size_correctly(void)
{
    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .size = 12345
    });

    CU_ASSERT_EQUAL(file_entry_get_size(entry_sut), 12345);
}

static void should_return_an_empty_device_when_a_NULL_entry_is_passed(void)
{
    const t_device device = file_entry_get_device(NULL);

    CU_ASSERT_EQUAL(device.major, 0);
    CU_ASSERT_EQUAL(device.minor, 0);
}

static void should_return_the_entry_device_correctly(void)
{
    const t_device device = { .major = 12, .minor = 34 };

    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .device = device
    });

    const t_device entry_device = file_entry_get_device(entry_sut);
    CU_ASSERT_EQUAL(entry_device.major, 12);
    CU_ASSERT_EQUAL(entry_device.minor, 34);
}

static void should_return_an_empty_modification_date_when_a_NULL_entry_is_passed(void)
{
    const t_date modification_date = file_entry_get_modification_date(NULL);

    CU_ASSERT_EQUAL(modification_date.day, 0);
    CU_ASSERT_EQUAL(modification_date.month, 0);
    CU_ASSERT_EQUAL(modification_date.year, 0);
    CU_ASSERT_EQUAL(modification_date.hour, 0);
    CU_ASSERT_EQUAL(modification_date.minute, 0);
    CU_ASSERT_EQUAL(modification_date.second, 0);
    CU_ASSERT_EQUAL(modification_date.timestamp, 0);
}

static void should_return_the_entry_modification_date_correctly(void)
{
    const t_date modification_date = {
        .day = 12,
        .month = 10,
        .year = 2026,
        .hour = 14,
        .minute = 10,
        .second = 42,
        .timestamp = 1791814242
    };

    replace_fixture_metadata(&entry_sut, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .modification_date = modification_date
    });

    const t_date entry_modification_date = file_entry_get_modification_date(entry_sut);
    CU_ASSERT_EQUAL(entry_modification_date.day, modification_date.day);
    CU_ASSERT_EQUAL(entry_modification_date.month, modification_date.month);
    CU_ASSERT_EQUAL(entry_modification_date.year, modification_date.year);
    CU_ASSERT_EQUAL(entry_modification_date.hour, modification_date.hour);
    CU_ASSERT_EQUAL(entry_modification_date.minute, modification_date.minute);
    CU_ASSERT_EQUAL(entry_modification_date.second, modification_date.second);
    CU_ASSERT_EQUAL(entry_modification_date.timestamp, modification_date.timestamp);
}

static void should_return_NULL_for_the_entry_link_target_if_a_NULL_entry_is_passed(void)
{
    CU_ASSERT_PTR_NULL(file_entry_get_link_target(NULL));
}

static void should_return_the_entry_link_target_correctly(void)
{
    file_entry_set_type(entry_sut, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(entry_sut, "target");

    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry_sut), "target");
}

static void should_not_set_the_entry_link_target_if_the_entry_is_not_a_symlink(void)
{
    file_entry_set_link_target(entry_sut, "target");

    CU_ASSERT_PTR_NULL(file_entry_get_link_target(entry_sut));
}

static void should_not_set_the_entry_link_target_if_a_NULL_target_is_passed(void)
{
    file_entry_set_type(entry_sut, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(entry_sut, "target");
    file_entry_set_link_target(entry_sut, NULL);

    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry_sut), "target");
}

static void should_not_set_the_entry_link_target_if_an_empty_target_is_passed(void)
{
    file_entry_set_type(entry_sut, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(entry_sut, "target");
    file_entry_set_link_target(entry_sut, "");

    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry_sut), "target");
}

static void should_not_fail_setting_the_entry_link_target_if_a_NULL_entry_is_passed(void)
{
    file_entry_set_link_target(NULL, "target");
}

static void should_return_a_length_of_zero_when_passed_a_NULL_file_entry_array(void)
{
    const unsigned int length = file_entry_array_get_length(NULL);

    CU_ASSERT_EQUAL(length, 0);
}

static void should_return_zero_total_blocks_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_total_blocks(NULL), 0);
}

static void should_return_zero_total_blocks_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_total_blocks(array_sut), 0);
}

static void should_return_the_sum_of_entry_blocks(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 5
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 12
    });
    t_file_entry *third_entry = file_entry_create("third", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 3
    });

    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);
    file_entry_array_push(array_sut, third_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_total_blocks(array_sut), 20);
}

static void should_return_zero_as_the_biggest_link_count_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).links, 0);
}

static void should_return_zero_as_the_biggest_link_count_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).links, 0);
}

static void should_return_biggest_link_count_width(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .link_count = 3
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .link_count = 10
    });
    t_file_entry *third_entry = file_entry_create("third", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .link_count = 5
    });

    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);
    file_entry_array_push(array_sut, third_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).links, 2);
}

static void should_return_zero_author_width_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).author, 0);
}

static void should_return_zero_group_width_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).group, 0);
}

static void should_return_zero_author_width_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).author, 0);
}

static void should_return_zero_group_width_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).group, 0);
}

static void should_return_biggest_author_width(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .author = "alice"
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .author = "longer-author"
    });
    t_file_entry *third_entry = file_entry_create("third", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .author = "bob"
    });

    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);
    file_entry_array_push(array_sut, third_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).author, 13);
}

static void should_return_biggest_group_width(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .group = "staff"
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .group = "dev"
    });
    t_file_entry *third_entry = file_entry_create("third", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .group = "longer-group"
    });

    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);
    file_entry_array_push(array_sut, third_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).group, 12);
}

static void should_return_zero_biggest_size_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).size, 0);
}

static void should_return_zero_biggest_device_width_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).device, 0);
}

static void should_return_zero_biggest_size_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).size, 0);
}

static void should_return_zero_biggest_device_width_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).device, 0);
}

static void should_return_biggest_size_width(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .size = 12
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .size = 1024
    });
    t_file_entry *third_entry = file_entry_create("third", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .size = 512
    });

    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);
    file_entry_array_push(array_sut, third_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).size, 4);
}

static void should_return_biggest_device_width(void)
{
    t_file_entry *first_entry = file_entry_create("first", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .device = (t_device){ .major = 3, .minor = 4 }
    });
    t_file_entry *second_entry = file_entry_create("second", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .device = (t_device){ .major = 1, .minor = 12 }
    });

    file_entry_set_type(first_entry, FILE_TYPE_CHARDEVICE);
    file_entry_set_type(second_entry, FILE_TYPE_BLOCKDEVICE);
    file_entry_array_push(array_sut, first_entry);
    file_entry_array_push(array_sut, second_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).device, 3);
}

static void should_return_zero_biggest_date_width_for_a_NULL_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(NULL).date, 0);
}

static void should_widen_columns_without_adding_an_entry_or_blocks(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR_WITH_STATS("directory", NULL,
            MOCK_BLOCKS(16), MOCK_HARDLINK_COUNT(12), MOCK_SIZE(10000),
            MOCK_AUTHOR("charlie"), MOCK_GROUP("developers"),
            .xattrs = MOCK_DEFAULT_ACL_XATTRS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("directory", KEEP_SYMLINK, METADATA_WITHOUT_OWNER);
    t_file_entry *entry = file_entry_create("file", NULL, &(t_file_metadata){
        .type = FILE_TYPE_UNKNOWN, .blocks = 4
    });
    file_entry_set_type(entry, FILE_TYPE_REGULAR);
    file_entry_array_push(array_sut, entry);

    file_entry_array_update_widths_from_stats(array_sut, stats);
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).author, 0);
    file_stats_destroy(&stats);
    stats = file_stats_retrieve("directory", KEEP_SYMLINK, METADATA_WITH_OWNER);
    file_entry_array_update_widths_from_stats(array_sut, stats);

    CU_ASSERT_EQUAL(file_entry_array_get_length(array_sut), 1);
    CU_ASSERT_PTR_EQUAL(file_entry_array_get_at(array_sut, 0), entry);
    CU_ASSERT_EQUAL(file_entry_array_get_total_blocks(array_sut), 4);
    CU_ASSERT_TRUE(file_entry_array_has_acl(array_sut));
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).links, 2);
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).size, 5);
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).author, 7);
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).group, 10);

    file_stats_destroy(&stats);
}

static void should_return_one_as_biggest_date_width_for_an_empty_array(void)
{
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).date, 1);
}

static void should_return_one_as_biggest_date_width_when_all_entries_are_unknown(void)
{
    file_entry_array_push(array_sut, file_entry_create("failed", NULL, NULL));

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).date, 1);
}

static void should_return_twelve_as_biggest_date_width_when_a_valid_entry_is_added(void)
{
    t_file_entry *valid_entry = file_entry_create("valid", NULL, NULL);

    file_entry_set_type(valid_entry, FILE_TYPE_REGULAR);
    file_entry_array_push(array_sut, file_entry_create("failed", NULL, NULL));
    file_entry_array_push(array_sut, valid_entry);

    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).date, 12);
}

static void should_return_the_correct_length(void)
{
    file_entry_array_push(array_sut, file_entry_create(DEFAULT_NAME, NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(DEFAULT_NAME, NULL, NULL));

    CU_ASSERT_EQUAL(file_entry_array_get_length(array_sut), 2);
}

static void should_return_NULL_for_an_entry_if_a_NULL_array_is_passed(void)
{
    const t_file_entry *entry = file_entry_array_get_at(NULL, 0);

    CU_ASSERT_PTR_NULL(entry);
}

static void should_return_NULL_for_an_entry_if_an_out_of_bounds_index_is_specified(void)
{
    file_entry_array_push(array_sut, file_entry_create("entry 0", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry 1", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry 2", NULL, NULL));

    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, 3));
    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, 17));
    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, -1));
}

static void should_return_the_entry_at_the_specified_index(void)
{
    file_entry_array_push(array_sut, file_entry_create("entry 0", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry 1", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry 2", NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create("entry 3", NULL, NULL));

    const t_file_entry *first_entry = file_entry_array_get_at(array_sut, 0);
    const t_file_entry *second_entry = file_entry_array_get_at(array_sut, 1);
    const t_file_entry *third_entry = file_entry_array_get_at(array_sut, 2);
    const t_file_entry *fourth_entry = file_entry_array_get_at(array_sut, 3);
    const char *first_entry_name = file_entry_get_name(first_entry);
    const char *second_entry_name = file_entry_get_name(second_entry);
    const char *third_entry_name = file_entry_get_name(third_entry);
    const char *fourth_entry_name = file_entry_get_name(fourth_entry);

    CU_ASSERT_STRING_EQUAL(first_entry_name, "entry 0");
    CU_ASSERT_STRING_EQUAL(second_entry_name, "entry 1");
    CU_ASSERT_STRING_EQUAL(third_entry_name, "entry 2");
    CU_ASSERT_STRING_EQUAL(fourth_entry_name, "entry 3");
}

static void should_not_fail_pushing_an_entry_to_a_NULL_array(void)
{
    file_entry_array_push(NULL, entry_sut);
}

static void should_not_fail_pushing_a_NULL_entry_to_an_array(void)
{
    file_entry_array_push(array_sut, NULL);
}

static void should_push_correctly_an_specified_entry(void)
{
    for (unsigned int i = 0; i < 10; i++)
    {
        file_entry_array_push(array_sut, file_entry_create("entry", NULL, NULL));
    }

    unsigned int i = 0;
    for (; i < 10; i++)
    {
        CU_ASSERT_PTR_NOT_NULL(file_entry_array_get_at(array_sut, i));
    }
    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, i));
}

static void should_not_fail_when_sorting_a_NULL_file_entry_array(void)
{
    file_entry_array_sort(NULL, parsed_arguments_get_sort_policy(NULL));
}

static void should_sort_the_file_operands_by_entry_name(void)
{
    const char *entry_names[] = { "2file", ".hiddir", "_file", "dir", "FILE", "zfile", "zzfile", "zz", NULL };
    file_entry_array_push(array_sut, file_entry_create(entry_names[0], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[1], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[2], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[3], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[4], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[5], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[6], NULL, NULL));
    file_entry_array_push(array_sut, file_entry_create(entry_names[7], NULL, NULL));

    file_entry_array_sort(array_sut, parsed_arguments_get_sort_policy(NULL));
    const t_file_entry *first_entry = file_entry_array_get_at(array_sut, 0);
    const t_file_entry *second_entry = file_entry_array_get_at(array_sut, 1);
    const t_file_entry *third_entry = file_entry_array_get_at(array_sut, 2);
    const t_file_entry *fourth_entry = file_entry_array_get_at(array_sut, 3);
    const t_file_entry *fifth_entry = file_entry_array_get_at(array_sut, 4);
    const t_file_entry *sixth_entry = file_entry_array_get_at(array_sut, 5);
    const t_file_entry *seventh_entry = file_entry_array_get_at(array_sut, 6);
    const t_file_entry *eighth_entry = file_entry_array_get_at(array_sut, 7);

    CU_ASSERT_STRING_EQUAL(file_entry_get_name(first_entry), entry_names[1]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(second_entry), entry_names[0]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(third_entry), entry_names[4]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(fourth_entry), entry_names[2]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(fifth_entry), entry_names[3]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(sixth_entry), entry_names[5]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(seventh_entry), entry_names[7]);
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(eighth_entry), entry_names[6]);
    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, 8));
}

static void should_sort_directory_entries_by_modification_time_with_ascii_name_ties_when_t_option_is_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-t", NULL };
    t_result *parsed_arguments_result = parse_arguments(1, arguments);
    t_parsed_arguments *parsed_arguments = result_get_value(parsed_arguments_result);
    const char *entry_names[] = { "old", "same_z", "same_a", "new" };
    const time_t modification_times[] = { 100, 200, 200, 300 };

    for (unsigned int i = 0; i < 4; i++)
    {
        t_file_entry *entry = file_entry_create(entry_names[i], NULL, &(t_file_metadata){
            .type = FILE_TYPE_UNKNOWN, .modification_date = date_from_time(modification_times[i])
        });
        file_entry_array_push(array_sut, entry);
    }

    file_entry_array_sort(array_sut, parsed_arguments_get_sort_policy(parsed_arguments));

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 0)), "new");
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 1)), "same_a");
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 2)), "same_z");
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 3)), "old");
    CU_ASSERT(verify_that_no_error_was_printed());

    parsed_arguments_destroy(&parsed_arguments);
    result_destroy(&parsed_arguments_result);
}

static void should_preserve_directory_entry_order_when_U_option_is_active(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR(".", ".", ".."),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    const char *arguments[] = { "-t", "-U", "-r", NULL };
    t_result *parsed_arguments_result = parse_arguments(3, arguments);
    t_parsed_arguments *parsed_arguments = result_get_value(parsed_arguments_result);
    const char *entry_names[] = { "m", "z", "a" };
    const time_t modification_times[] = { 200, 300, 100 };

    for (unsigned int i = 0; i < 3; i++)
    {
        t_file_entry *entry = file_entry_create(entry_names[i], NULL, &(t_file_metadata){
            .type = FILE_TYPE_UNKNOWN, .modification_date = date_from_time(modification_times[i])
        });
        file_entry_array_push(array_sut, entry);
    }

    file_entry_array_sort(array_sut, parsed_arguments_get_sort_policy(parsed_arguments));

    CU_ASSERT_TRUE(result_has_succeed(parsed_arguments_result));
    for (unsigned int i = 0; i < 3; i++)
        CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, i)), entry_names[i]);
    CU_ASSERT_PTR_NULL(file_entry_array_get_at(array_sut, 3));

    parsed_arguments_destroy(&parsed_arguments);
    result_destroy(&parsed_arguments_result);
}

static void should_sort_entries_by_access_time_and_break_exact_ties_by_name(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("a", .stats.st_atim = { 100, 1 }, .stats.st_mtim = { 300, 0 }),
        MOCK_FILE_WITH_STATS("b", .stats.st_atim = { 100, 2 }, .stats.st_mtim = { 200, 0 }),
        MOCK_FILE_WITH_STATS("c", .stats.st_atim = { 100, 2 }, .stats.st_mtim = { 100, 0 }),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    const char *names[] = { "c", "a", "b" };
    for (unsigned int i = 0; i < 3; i++)
    {
        t_file_stats *stats = file_stats_retrieve(names[i], KEEP_SYMLINK, METADATA_BASIC);
        file_entry_array_push(array_sut, file_entry_create(names[i], NULL, file_stats_get_metadata(stats)));
        file_stats_destroy(&stats);
    }

    const char *args[] = { "-u", NULL };
    t_result *result = parse_arguments(1, args);
    t_parsed_arguments *parsed_arguments = result_get_value(result);

    file_entry_array_sort(array_sut, parsed_arguments_get_sort_policy(parsed_arguments));

    CU_ASSERT_TRUE(result_has_succeed(result));
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 0)), "b");
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 1)), "c");
    CU_ASSERT_STRING_EQUAL(file_entry_get_name(file_entry_array_get_at(array_sut, 2)), "a");
    CU_ASSERT(verify_that_no_error_was_printed());

    parsed_arguments_destroy(&parsed_arguments);
    result_destroy(&result);
}

static void should_track_validity_as_the_entry_type_changes(void)
{
    CU_ASSERT_FALSE(file_entry_is_valid(NULL));
    CU_ASSERT_FALSE(file_entry_is_valid(entry_sut));
    file_entry_set_type(entry_sut, FILE_TYPE_REGULAR);
    CU_ASSERT_TRUE(file_entry_is_valid(entry_sut));
    file_entry_set_type(entry_sut, FILE_TYPE_UNKNOWN);
    CU_ASSERT_FALSE(file_entry_is_valid(entry_sut));
}

static void should_return_neutral_metadata_for_a_missing_entry(void)
{
    CU_ASSERT_EQUAL(file_entry_get_name_length(NULL), 0);
    CU_ASSERT_EQUAL(file_entry_get_acl_type(NULL), FILE_ACL_UNKNOWN);
    CU_ASSERT_EQUAL(file_entry_get_access_date(NULL).timestamp, 0);
    CU_ASSERT_FALSE(file_entry_can_be_recursed(NULL));
}

static void should_replace_a_link_target_independently_of_the_callers_buffer(void)
{
    char replacement[] = "new";
    file_entry_set_type(entry_sut, FILE_TYPE_SYMLINK);
    file_entry_set_link_target(entry_sut, "old");
    file_entry_set_link_target(entry_sut, replacement);
    replacement[0] = 'X';
    CU_ASSERT_STRING_EQUAL(file_entry_get_link_target(entry_sut), "new");
}

static void should_include_operand_widths_without_counting_the_operand_as_a_row(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_DIR_WITH_STATS("dir", NULL, MOCK_BLOCKS(100), MOCK_SIZE(12345),
            MOCK_HARDLINK_COUNT(12), MOCK_AUTHOR("alice"), MOCK_GROUP("staff"),
            .xattrs = MOCK_REAL_ACL_XATTRS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(tree);
    t_file_stats *stats = file_stats_retrieve("dir", KEEP_SYMLINK, METADATA_WITH_OWNER);
    CU_ASSERT_PTR_NOT_NULL_FATAL(stats);
    file_entry_array_update_widths_from_stats(NULL, stats);
    file_entry_array_update_widths_from_stats(array_sut, stats);
    file_entry_array_push(array_sut, file_entry_create("file", NULL,
        &(t_file_metadata){ .type = FILE_TYPE_REGULAR, .blocks = 3, .size = 1 }));
    CU_ASSERT_EQUAL(file_entry_array_get_widths(array_sut).size, 1);
    CU_ASSERT_FALSE(file_entry_array_has_acl(array_sut));

    file_entry_array_update_widths_from_stats(array_sut, stats);
    file_entry_array_update_widths_from_stats(array_sut, NULL);
    file_stats_destroy(&stats);
    const t_listing_widths widths = file_entry_array_get_widths(array_sut);
    CU_ASSERT_EQUAL(widths.links, 2);
    CU_ASSERT_EQUAL(widths.size, 5);
    CU_ASSERT_EQUAL(widths.author, 5);
    CU_ASSERT_EQUAL(widths.group, 5);
    CU_ASSERT_TRUE(file_entry_array_has_acl(array_sut));
    CU_ASSERT_EQUAL(file_entry_array_get_length(array_sut), 1);
    CU_ASSERT_EQUAL(file_entry_array_get_total_blocks(array_sut), 3);
}

void register_file_entry_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, test_setup, test_teardown);

    if (suite != NULL)
    {
        CU_add_test(suite, "return neutral metadata for a missing entry", should_return_neutral_metadata_for_a_missing_entry);
        CU_add_test(suite, "replace a link target independently of the callers buffer", should_replace_a_link_target_independently_of_the_callers_buffer);
        CU_add_test(suite, "include operand widths without counting the operand as a row", should_include_operand_widths_without_counting_the_operand_as_a_row);
        CU_add_test(suite, "should_sort_entries_by_access_time_and_break_exact_ties_by_name", should_sort_entries_by_access_time_and_break_exact_ties_by_name);
        CU_add_test(suite, "should_preserve_directory_entry_order_when_U_option_is_active", should_preserve_directory_entry_order_when_U_option_is_active);
        CU_add_test(suite, "entry validity follows its type", should_track_validity_as_the_entry_type_changes);
        CU_add_test(suite, "should_create_file_entry_correctly", should_create_file_entry_correctly);
        CU_add_test(suite, "should_create_a_file_entry_from_stats", should_create_a_file_entry_from_stats);
        CU_add_test(suite, "should_copy_acl_type_from_stats_to_file_entry", should_copy_acl_type_from_stats_to_file_entry);
        CU_add_test(suite, "should_set_optional_metadata_from_symlink_stats", should_set_optional_metadata_from_symlink_stats);
        CU_add_test(suite, "should_create_an_invalid_entry_when_stats_are_missing", should_create_an_invalid_entry_when_stats_are_missing);
        CU_add_test(suite, "should_not_retrieve_the_link_target_when_creating_a_file_entry_from_symlink_stats", should_not_retrieve_the_link_target_when_creating_a_file_entry_from_symlink_stats);
        CU_add_test(suite, "should_create_file_entry_array_correctly", should_create_file_entry_array_correctly);
        CU_add_test(suite, "should_track_real_acls_in_a_file_entry_array", should_track_real_acls_in_a_file_entry_array);
        CU_add_test(suite, "should_fail_to_create_an_entry_if_a_NULL_file_name_is_passed", should_fail_to_create_an_entry_if_a_NULL_file_name_is_passed);
        CU_add_test(suite, "should_fail_to_create_an_entry_if_an_empty_file_name_is_passed", should_fail_to_create_an_entry_if_an_empty_file_name_is_passed);
        CU_add_test(suite, "should_destroy_file_entry_correctly", should_destroy_file_entry_correctly);
        CU_add_test(suite, "should_destroy_file_entry_array_correctly", should_destroy_file_entry_array_correctly);
        CU_add_test(suite, "should_not_fail_to_destroy_a_file_entry_when_a_null_pointer_is_passed", should_not_fail_to_destroy_a_file_entry_when_a_null_pointer_is_passed);
        CU_add_test(suite, "should_not_fail_to_destroy_a_file_entry_that_is_already_null", should_not_fail_to_destroy_a_file_entry_that_is_already_null);
        CU_add_test(suite, "should_not_fail_to_destroy_a_file_entry_array_when_a_null_pointer_is_passed", should_not_fail_to_destroy_a_file_entry_array_when_a_null_pointer_is_passed);
        CU_add_test(suite, "should_not_fail_to_destroy_a_file_entry_array_that_is_already_null", should_not_fail_to_destroy_a_file_entry_array_that_is_already_null);
        CU_add_test(suite, "should_return_NULL_for_the_entry_name_if_a_NULL_entry_is_passed", should_return_NULL_for_the_entry_name_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "default lookup path", should_use_the_name_as_the_default_lookup_path);
        CU_add_test(suite, "independent name, lookup path and target", should_keep_the_display_name_separate_from_the_lookup_path);
        CU_add_test(suite, "should_return_zero_blocks_when_a_NULL_entry_is_passed", should_return_zero_blocks_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_blocks_correctly", should_return_the_entry_blocks_correctly);
        CU_add_test(suite, "should_return_no_permissions_when_a_NULL_entry_is_passed", should_return_no_permissions_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_permissions_correctly", should_return_the_entry_permissions_correctly);
        CU_add_test(suite, "should_return_unknown_for_the_entry_file_type_if_a_NULL_entry_is_passed", should_return_unknown_for_the_entry_file_type_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_file_type_correctly", should_return_the_entry_file_type_correctly);
        CU_add_test(suite, "should_not_fail_setting_the_entry_file_type_if_a_NULL_file_entry_is_passed", should_not_fail_setting_the_entry_file_type_if_a_NULL_file_entry_is_passed);
        CU_add_test(suite, "should_not_set_the_entry_file_type_if_none_file_type_is_passed", should_not_set_the_entry_file_type_if_none_file_type_is_passed);
        CU_add_test(suite, "should_return_zero_link_count_when_a_NULL_entry_is_passed", should_return_zero_link_count_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_link_count_correctly", should_return_the_entry_link_count_correctly);
        CU_add_test(suite, "should_return_NULL_for_the_entry_author_if_a_NULL_entry_is_passed", should_return_NULL_for_the_entry_author_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_author_correctly", should_return_the_entry_author_correctly);
        CU_add_test(suite, "should_return_NULL_for_the_entry_group_if_a_NULL_entry_is_passed", should_return_NULL_for_the_entry_group_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_group_correctly", should_return_the_entry_group_correctly);
        CU_add_test(suite, "should_return_zero_size_when_a_NULL_entry_is_passed", should_return_zero_size_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_size_correctly", should_return_the_entry_size_correctly);
        CU_add_test(suite, "should_return_an_empty_device_when_a_NULL_entry_is_passed", should_return_an_empty_device_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_device_correctly", should_return_the_entry_device_correctly);
        CU_add_test(suite, "should_return_an_empty_modification_date_when_a_NULL_entry_is_passed", should_return_an_empty_modification_date_when_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_modification_date_correctly", should_return_the_entry_modification_date_correctly);
        CU_add_test(suite, "should_return_NULL_for_the_entry_link_target_if_a_NULL_entry_is_passed", should_return_NULL_for_the_entry_link_target_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_the_entry_link_target_correctly", should_return_the_entry_link_target_correctly);
        CU_add_test(suite, "should_not_set_the_entry_link_target_if_the_entry_is_not_a_symlink", should_not_set_the_entry_link_target_if_the_entry_is_not_a_symlink);
        CU_add_test(suite, "should_not_set_the_entry_link_target_if_a_NULL_target_is_passed", should_not_set_the_entry_link_target_if_a_NULL_target_is_passed);
        CU_add_test(suite, "should_not_set_the_entry_link_target_if_an_empty_target_is_passed", should_not_set_the_entry_link_target_if_an_empty_target_is_passed);
        CU_add_test(suite, "should_not_fail_setting_the_entry_link_target_if_a_NULL_entry_is_passed", should_not_fail_setting_the_entry_link_target_if_a_NULL_entry_is_passed);
        CU_add_test(suite, "should_return_a_length_of_zero_when_passed_a_NULL_file_entry_array", should_return_a_length_of_zero_when_passed_a_NULL_file_entry_array);
        CU_add_test(suite, "should_return_zero_total_blocks_for_a_NULL_array", should_return_zero_total_blocks_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_total_blocks_for_an_empty_array", should_return_zero_total_blocks_for_an_empty_array);
        CU_add_test(suite, "should_return_the_sum_of_entry_blocks", should_return_the_sum_of_entry_blocks);
        CU_add_test(suite, "should_return_zero_as_the_biggest_link_count_for_a_NULL_array", should_return_zero_as_the_biggest_link_count_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_as_the_biggest_link_count_for_an_empty_array", should_return_zero_as_the_biggest_link_count_for_an_empty_array);
        CU_add_test(suite, "should_return_biggest_link_count_width", should_return_biggest_link_count_width);
        CU_add_test(suite, "should_return_zero_author_width_for_a_NULL_array", should_return_zero_author_width_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_group_width_for_a_NULL_array", should_return_zero_group_width_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_author_width_for_an_empty_array", should_return_zero_author_width_for_an_empty_array);
        CU_add_test(suite, "should_return_zero_group_width_for_an_empty_array", should_return_zero_group_width_for_an_empty_array);
        CU_add_test(suite, "should_return_biggest_author_width", should_return_biggest_author_width);
        CU_add_test(suite, "should_return_biggest_group_width", should_return_biggest_group_width);
        CU_add_test(suite, "should_return_zero_biggest_size_for_a_NULL_array", should_return_zero_biggest_size_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_biggest_device_width_for_a_NULL_array", should_return_zero_biggest_device_width_for_a_NULL_array);
        CU_add_test(suite, "should_return_zero_biggest_size_for_an_empty_array", should_return_zero_biggest_size_for_an_empty_array);
        CU_add_test(suite, "should_return_zero_biggest_device_width_for_an_empty_array", should_return_zero_biggest_device_width_for_an_empty_array);
        CU_add_test(suite, "should_return_biggest_size_width", should_return_biggest_size_width);
        CU_add_test(suite, "should_return_biggest_device_width", should_return_biggest_device_width);
        CU_add_test(suite, "should_widen_columns_without_adding_an_entry_or_blocks", should_widen_columns_without_adding_an_entry_or_blocks);
        CU_add_test(suite, "should_return_zero_biggest_date_width_for_a_NULL_array", should_return_zero_biggest_date_width_for_a_NULL_array);
        CU_add_test(suite, "should_return_one_as_biggest_date_width_for_an_empty_array", should_return_one_as_biggest_date_width_for_an_empty_array);
        CU_add_test(suite, "should_return_one_as_biggest_date_width_when_all_entries_are_unknown", should_return_one_as_biggest_date_width_when_all_entries_are_unknown);
        CU_add_test(suite, "should_return_twelve_as_biggest_date_width_when_a_valid_entry_is_added", should_return_twelve_as_biggest_date_width_when_a_valid_entry_is_added);
        CU_add_test(suite, "should_return_the_correct_length", should_return_the_correct_length);
        CU_add_test(suite, "should_return_NULL_for_an_entry_if_a_NULL_array_is_passed", should_return_NULL_for_an_entry_if_a_NULL_array_is_passed);
        CU_add_test(suite, "should_return_NULL_for_an_entry_if_an_out_of_bounds_index_is_specified", should_return_NULL_for_an_entry_if_an_out_of_bounds_index_is_specified);
        CU_add_test(suite, "should_return_the_entry_at_the_specified_index", should_return_the_entry_at_the_specified_index);
        CU_add_test(suite, "should_not_fail_pushing_an_entry_to_a_NULL_array", should_not_fail_pushing_an_entry_to_a_NULL_array);
        CU_add_test(suite, "should_not_fail_pushing_a_NULL_entry_to_an_array", should_not_fail_pushing_a_NULL_entry_to_an_array);
        CU_add_test(suite, "should_push_correctly_an_specified_entry", should_push_correctly_an_specified_entry);
        CU_add_test(suite, "should_not_fail_when_sorting_a_NULL_file_entry_array", should_not_fail_when_sorting_a_NULL_file_entry_array);
        CU_add_test(suite, "should_sort_the_file_operands_by_entry_name", should_sort_the_file_operands_by_entry_name);
        CU_add_test(suite, "should_sort_directory_entries_by_modification_time_with_ascii_name_ties_when_t_option_is_active", should_sort_directory_entries_by_modification_time_with_ascii_name_ties_when_t_option_is_active);
    }
}
