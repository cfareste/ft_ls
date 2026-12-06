#include <string.h>
#include "mocks.h"
#include "suites.h"
#include "identity.h"
#include "file_stats.h"
#include "CUnit/CUnit.h"

#define SUITE_NAME "file_stats"
#define LINK_BUFFER_SIZE 300
#define ACL_TYPE_CASE_COUNT 4

static void test_setup(void)
{
    reset_printing_buffer();
    vfs_mock_reset();
}

static void should_create_file_stats_correctly(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("valid_file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("valid_file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_PTR_NOT_NULL(stats);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_detect_the_acl_type_for_each_file(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("no_acl"),
        MOCK_LGETXATTR_ERROR(EACCES, "unknown_acl"),
        MOCK_FILE_SELINUX_ACL("selinux_only"),
        MOCK_FILE_REAL_ACL("real_acl"),
        MOCK_FILE_UNKNOWN_WITH_SELINUX_ACL("access_denied_with_selinux", EACCES),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *no_acl = file_stats_retrieve("no_acl", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *unknown_acl = file_stats_retrieve("unknown_acl", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *selinux_only = file_stats_retrieve("selinux_only", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *real_acl = file_stats_retrieve("real_acl", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *access_denied_with_selinux = file_stats_retrieve("access_denied_with_selinux", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_EQUAL(file_stats_get_acl_type(no_acl), FILE_ACL_NONE);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(unknown_acl), FILE_ACL_UNKNOWN);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(selinux_only), FILE_ACL_SELINUX_ONLY);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(real_acl), FILE_ACL_REAL);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(access_denied_with_selinux), FILE_ACL_SELINUX_ONLY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&no_acl);
    file_stats_destroy(&unknown_acl);
    file_stats_destroy(&selinux_only);
    file_stats_destroy(&real_acl);
    file_stats_destroy(&access_denied_with_selinux);
}

static void should_detect_default_posix_acl_and_probe_selinux_when_xattrs_are_unsupported(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR_DEFAULT_ACL("default_acl"),
        MOCK_FILE_WITH_STATS("default_acl_on_file", .xattrs = MOCK_DEFAULT_ACL_XATTRS),
        MOCK_FILE_UNSUPPORTED_WITH_SELINUX_ACL("unsupported_posix_with_selinux"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *default_acl = file_stats_retrieve("default_acl", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *default_acl_on_file = file_stats_retrieve("default_acl_on_file", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *unsupported_posix_with_selinux = file_stats_retrieve("unsupported_posix_with_selinux", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(default_acl));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(default_acl), FILE_ACL_REAL);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(default_acl_on_file));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(default_acl_on_file), FILE_ACL_NONE);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(unsupported_posix_with_selinux));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(unsupported_posix_with_selinux), FILE_ACL_SELINUX_ONLY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&default_acl);
    file_stats_destroy(&default_acl_on_file);
    file_stats_destroy(&unsupported_posix_with_selinux);
}

static void should_only_check_selinux_attributes_for_symlinks(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_SYMLINK_SELINUX_ACL("link", "target"),
        MOCK_FILE("target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("link", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_EQUAL(file_stats_get_type(stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(stats));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(stats), FILE_ACL_SELINUX_ONLY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_classify_acl_retrieval_errors(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_LGETXATTR_ERROR(EPERM, "permission_denied"),
        MOCK_LGETXATTR_ERROR(ENOENT, "missing_xattr_target"),
        MOCK_ENTRY_WITH_STATS("unsupported", DEFAULT_FILE_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = EOPNOTSUPP }), .stats.st_dev = 1),
        MOCK_LGETXATTR_ERROR(EIO, "unexpected"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *permission_denied = file_stats_retrieve("permission_denied", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *missing_xattr_target = file_stats_retrieve("missing_xattr_target", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *unsupported = file_stats_retrieve("unsupported", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *unexpected = file_stats_retrieve("unexpected", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(permission_denied));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(permission_denied), FILE_ACL_UNKNOWN);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(missing_xattr_target));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(missing_xattr_target), FILE_ACL_UNKNOWN);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(unsupported));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(unsupported), FILE_ACL_NONE);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(unexpected));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(unexpected), FILE_ACL_UNKNOWN);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&permission_denied);
    file_stats_destroy(&missing_xattr_target);
    file_stats_destroy(&unsupported);
    file_stats_destroy(&unexpected);
}

static void assert_acl_type(const char *path, const t_file_acl_type expected)
{
    t_file_stats *stats = file_stats_retrieve(path, KEEP_SYMLINK, METADATA_WITHOUT_OWNER);
    CU_ASSERT_PTR_NOT_NULL(stats);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(stats), expected);
    file_stats_destroy(&stats);
}

static void should_skip_acl_queries_on_the_same_device_after_all_file_attributes_are_unsupported(void)
{
    const t_vfs_mock_xattr attributes[] = {
        { .name = "system.posix_acl_access", .error = ENOTSUP },
        { .name = "system.posix_acl_default", .size = 1 },
        { .name = "security.selinux", .error = EOPNOTSUPP },
        { .name = NULL }
    };
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("first", .xattrs = attributes),
        MOCK_FILE_REAL_ACL("same_device"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    trace_start();
    assert_acl_type("first", FILE_ACL_NONE);
    assert_acl_type("same_device", FILE_ACL_NONE);
    CU_ASSERT_STRING_EQUAL(trace_finish(),
        "lstat first\nlgetxattr first\nattribute system.posix_acl_access\n"
        "lgetxattr first\nattribute security.selinux\nlstat same_device\n");
}

static void should_only_skip_acl_queries_on_the_last_unsupported_device(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY_WITH_STATS("first_dir", DEFAULT_DIR_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = ENOTSUP }), .stats.st_dev = 11),
        MOCK_FILE_WITH_STATS("acl_on_first", .stats.st_dev = 11, .xattrs = MOCK_REAL_ACL_XATTRS),
        MOCK_FILE_WITH_STATS("acl_on_second", .stats.st_dev = 12, .xattrs = MOCK_REAL_ACL_XATTRS),
        MOCK_ENTRY_WITH_STATS("second_file", DEFAULT_FILE_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = EOPNOTSUPP }), .stats.st_dev = 12),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    trace_start();
    assert_acl_type("first_dir", FILE_ACL_NONE);
    assert_acl_type("acl_on_first", FILE_ACL_NONE);
    CU_ASSERT_STRING_EQUAL(trace_finish(),
        "lstat first_dir\nlgetxattr first_dir\nattribute system.posix_acl_access\n"
        "lgetxattr first_dir\nattribute system.posix_acl_default\n"
        "lgetxattr first_dir\nattribute security.selinux\nlstat acl_on_first\n");

    assert_acl_type("acl_on_second", FILE_ACL_REAL);
    assert_acl_type("acl_on_first", FILE_ACL_NONE);
    assert_acl_type("second_file", FILE_ACL_NONE);
    assert_acl_type("acl_on_first", FILE_ACL_REAL);
    assert_acl_type("acl_on_second", FILE_ACL_NONE);
}

static void should_keep_querying_acls_after_an_attribute_is_present_or_fails_for_another_reason(void)
{
    const struct {
        mode_t mode;
        int access_error;
        int default_error;
        int selinux_error;
        t_file_acl_type result;
    } cases[] = {
        { DEFAULT_FILE_MODE, ENOTSUP, ENOTSUP, ENODATA, FILE_ACL_NONE },
        { DEFAULT_FILE_MODE, ENODATA, ENOTSUP, ENOTSUP, FILE_ACL_NONE },
        { DEFAULT_FILE_MODE, EACCES, ENOTSUP, ENOTSUP, FILE_ACL_UNKNOWN },
        { DEFAULT_FILE_MODE, ENOTSUP, ENOTSUP, EACCES, FILE_ACL_UNKNOWN },
        { DEFAULT_FILE_MODE, EIO, ENOTSUP, ENOTSUP, FILE_ACL_UNKNOWN },
        { DEFAULT_FILE_MODE, ENOTSUP, ENOTSUP, 0, FILE_ACL_SELINUX_ONLY },
        { DEFAULT_FILE_MODE, 0, ENOTSUP, ENOTSUP, FILE_ACL_REAL },
        { DEFAULT_DIR_MODE, ENOTSUP, ENODATA, ENOTSUP, FILE_ACL_NONE },
        { DEFAULT_DIR_MODE, ENOTSUP, EACCES, ENOTSUP, FILE_ACL_UNKNOWN },
        { DEFAULT_DIR_MODE, ENOTSUP, 0, ENOTSUP, FILE_ACL_REAL }
    };

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
    {
        const t_vfs_mock_xattr attributes[] = {
            { .name = "system.posix_acl_access", .size = 1, .error = cases[i].access_error },
            { .name = "system.posix_acl_default", .size = 1, .error = cases[i].default_error },
            { .name = "security.selinux", .size = 1, .error = cases[i].selinux_error },
            { .name = NULL }
        };
        const t_vfs_mock_entry vfs[] = {
            MOCK_ENTRY_WITH_STATS("first", cases[i].mode, NULL, NULL, NO_ERRORS,
                .stats.st_dev = i, .xattrs = attributes),
            MOCK_FILE_WITH_STATS("same_device", .stats.st_dev = i, .xattrs = MOCK_REAL_ACL_XATTRS),
            MOCK_NULL_TERMINATOR()
        };
        vfs_mock_setup(vfs);

        assert_acl_type("first", cases[i].result);
        assert_acl_type("same_device", FILE_ACL_REAL);
    }
}

static void should_skip_cached_acl_queries_for_symlinks_without_recording_their_failures(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY_WITH_STATS("unsupported_link", DEFAULT_SYMLINK_MODE, NULL, "target",
            ((t_vfs_mock_errors){ .lgetxattr_errno = ENOTSUP }), .stats.st_dev = 11),
        MOCK_ENTRY_WITH_STATS("unsupported_file", DEFAULT_FILE_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = ENOTSUP }), .stats.st_dev = 11),
        MOCK_SYMLINK_WITH_STATS("same_device_link", "target", .stats.st_dev = 11,
            .xattrs = MOCK_SYMLINK_SELINUX_XATTRS),
        MOCK_FILE_WITH_STATS("same_device_file", .stats.st_dev = 11, .xattrs = MOCK_REAL_ACL_XATTRS),
        MOCK_FILE("target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    assert_acl_type("unsupported_link", FILE_ACL_NONE);
    assert_acl_type("same_device_file", FILE_ACL_REAL);
    assert_acl_type("unsupported_file", FILE_ACL_NONE);

    trace_start();
    assert_acl_type("same_device_link", FILE_ACL_NONE);
    CU_ASSERT_STRING_EQUAL(trace_finish(), "lstat same_device_link\nreadlink same_device_link\n");
}

static void should_query_a_symlink_on_a_different_device_from_its_cached_target(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY_WITH_STATS("unsupported_dir", DEFAULT_DIR_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = ENOTSUP }), .stats.st_dev = 11),
        MOCK_SYMLINK_WITH_STATS("link", "unsupported_dir", .stats.st_dev = 12,
            .xattrs = MOCK_SYMLINK_SELINUX_XATTRS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    assert_acl_type("unsupported_dir", FILE_ACL_NONE);
    assert_acl_type("link", FILE_ACL_SELINUX_ONLY);
}

static void should_only_query_acls_after_successfully_retrieving_stats_for_a_long_listing(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY("basic", DEFAULT_DIR_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = ENOTSUP })),
        MOCK_ENTRY("failed", DEFAULT_FILE_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lstat_errno = EACCES, .lgetxattr_errno = ENOTSUP })),
        MOCK_FILE_REAL_ACL("same_device"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    trace_start();
    t_file_stats *basic = file_stats_retrieve("basic", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    CU_ASSERT_PTR_NOT_NULL(basic);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(basic), FILE_ACL_NONE);
    CU_ASSERT_PTR_NULL(file_stats_retrieve("failed", KEEP_SYMLINK, METADATA_WITHOUT_OWNER));
    CU_ASSERT_STRING_EQUAL(trace_finish(), "stat basic\nlstat failed\n");
    file_stats_destroy(&basic);

    assert_acl_type("same_device", FILE_ACL_REAL);
}

static void should_return_NULL_when_creating_file_stats_with_a_NULL_path(void)
{
    const t_file_stats *stats = file_stats_retrieve(NULL, FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    const t_file_stats *no_following_stats = file_stats_retrieve(NULL, KEEP_SYMLINK, METADATA_BASIC);

    CU_ASSERT_PTR_NULL(stats);
    CU_ASSERT_PTR_NULL(no_following_stats);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_NULL_when_creating_file_stats_with_an_empty_path(void)
{
    const t_file_stats *stats = file_stats_retrieve("", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    const t_file_stats *no_following_stats = file_stats_retrieve("", KEEP_SYMLINK, METADATA_BASIC);

    CU_ASSERT_PTR_NULL(stats);
    CU_ASSERT_PTR_NULL(no_following_stats);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_destroy_file_stats_correctly(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("valid_file"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("valid_file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    file_stats_destroy(&stats);

    CU_ASSERT_PTR_NULL(stats);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_not_fail_to_destroy_file_stats_if_a_NULL_pointer_is_passed(void)
{
    file_stats_destroy(NULL);

    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_not_fail_to_destroy_file_stats_if_a_NULL_file_stats_is_passed(void)
{
    t_file_stats *invalid_stats = NULL;

    file_stats_destroy(&invalid_stats);

    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_zero_permissions_when_a_NULL_file_stats_are_specified(void)
{
    CU_ASSERT_EQUAL(file_stats_get_permissions(NULL), PERM_NONE);
}

static void should_return_permissions_for_a_file_and_directory(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_ENTRY("file", S_IFREG | 0640, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("dir", S_IFDIR | 0751, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("setuid", S_IFREG | S_ISUID | 0640, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("setgid", S_IFREG | S_ISGID | 0640, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("sticky", S_IFDIR | S_ISVTX | 0755, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("setuid_setgid", S_IFREG | S_ISUID | S_ISGID | 0750, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("setgid_sticky", S_IFDIR | S_ISGID | S_ISVTX | 0770, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("setuid_sticky", S_IFREG | S_ISUID | S_ISVTX | 0750, NULL, NULL, NO_ERRORS),
        MOCK_ENTRY("all_special_bits", S_IFDIR | S_ISUID | S_ISGID | S_ISVTX | 0751, NULL, NULL, NO_ERRORS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *file_stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *directory_stats = file_stats_retrieve("dir", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *setuid_stats = file_stats_retrieve("setuid", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *setgid_stats = file_stats_retrieve("setgid", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *sticky_stats = file_stats_retrieve("sticky", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *setuid_setgid_stats = file_stats_retrieve("setuid_setgid", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *setgid_sticky_stats = file_stats_retrieve("setgid_sticky", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *setuid_sticky_stats = file_stats_retrieve("setuid_sticky", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *all_special_bits_stats = file_stats_retrieve("all_special_bits", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_permissions(file_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ);
    CU_ASSERT_EQUAL(file_stats_get_permissions(directory_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_EXECUTE | PERM_OTHER_EXECUTE);
    CU_ASSERT_EQUAL(file_stats_get_permissions(setuid_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_SETUID);
    CU_ASSERT_EQUAL(file_stats_get_permissions(setgid_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_GROUP_READ | PERM_SETGID);
    CU_ASSERT_EQUAL(file_stats_get_permissions(sticky_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_EXECUTE | PERM_OTHER_READ
        | PERM_OTHER_EXECUTE | PERM_STICKY);
    CU_ASSERT_EQUAL(file_stats_get_permissions(setuid_setgid_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_EXECUTE | PERM_SETUID | PERM_SETGID);
    CU_ASSERT_EQUAL(file_stats_get_permissions(setgid_sticky_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_WRITE | PERM_GROUP_EXECUTE
        | PERM_SETGID | PERM_STICKY);
    CU_ASSERT_EQUAL(file_stats_get_permissions(setuid_sticky_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_EXECUTE | PERM_SETUID | PERM_STICKY);
    CU_ASSERT_EQUAL(file_stats_get_permissions(all_special_bits_stats),
        PERM_OWNER_READ | PERM_OWNER_WRITE | PERM_OWNER_EXECUTE
        | PERM_GROUP_READ | PERM_GROUP_EXECUTE | PERM_OTHER_EXECUTE
        | PERM_SETUID | PERM_SETGID | PERM_STICKY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&file_stats);
    file_stats_destroy(&directory_stats);
    file_stats_destroy(&setuid_stats);
    file_stats_destroy(&setgid_stats);
    file_stats_destroy(&sticky_stats);
    file_stats_destroy(&setuid_setgid_stats);
    file_stats_destroy(&setgid_sticky_stats);
    file_stats_destroy(&setuid_sticky_stats);
    file_stats_destroy(&all_special_bits_stats);
}

static void should_return_unknown_file_type_when_a_NULL_file_stats_are_specified(void)
{
    const t_file_type invalid = file_stats_get_type(NULL);

    CU_ASSERT_EQUAL(invalid, FILE_TYPE_UNKNOWN);
    CU_ASSERT(verify_that_no_error_was_printed());
}

static void should_return_the_file_stats_of_the_specified_non_link_files(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("reg_file"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_CHAR_DEVICE("char_device"),
        MOCK_BLOCK_DEVICE("block_device"),
        MOCK_FIFO("pipe"),
        MOCK_SOCKET("socket"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *reg_file_stats = file_stats_retrieve("reg_file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *dir_stats = file_stats_retrieve("dir", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *chardevice_stats = file_stats_retrieve("char_device", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *blockdevice_stats = file_stats_retrieve("block_device", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *fifo_stats = file_stats_retrieve("pipe", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *socket_stats = file_stats_retrieve("socket", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(reg_file_stats), FILE_TYPE_REGULAR);
    CU_ASSERT_EQUAL(file_stats_get_type(dir_stats), FILE_TYPE_DIRECTORY);
    CU_ASSERT_EQUAL(file_stats_get_type(chardevice_stats), FILE_TYPE_CHARDEVICE);
    CU_ASSERT_EQUAL(file_stats_get_type(blockdevice_stats), FILE_TYPE_BLOCKDEVICE);
    CU_ASSERT_EQUAL(file_stats_get_type(fifo_stats), FILE_TYPE_FIFO);
    CU_ASSERT_EQUAL(file_stats_get_type(socket_stats), FILE_TYPE_SOCKET);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&reg_file_stats);
    file_stats_destroy(&dir_stats);
    file_stats_destroy(&chardevice_stats);
    file_stats_destroy(&blockdevice_stats);
    file_stats_destroy(&fifo_stats);
    file_stats_destroy(&socket_stats);
}

static void should_return_link_file_stats_if_the_specified_files_are_symlinks_to_non_directories(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("reg"),
        MOCK_CHAR_DEVICE("char_device"),
        MOCK_BLOCK_DEVICE("block_device"),
        MOCK_FIFO("pipe"),
        MOCK_SOCKET("socket"),
        MOCK_SYMLINK("sym_reg", "reg"),
        MOCK_SYMLINK("sym_char", "char_device"),
        MOCK_SYMLINK("sym_block", "block_device"),
        MOCK_SYMLINK("sym_pipe", "pipe"),
        MOCK_SYMLINK("sym_sock", "socket"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *reg_link_stats = file_stats_retrieve("sym_reg", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *char_link_stats = file_stats_retrieve("sym_char", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *block_link_stats = file_stats_retrieve("sym_block", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *pipe_link_stats = file_stats_retrieve("sym_pipe", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *sock_link_stats = file_stats_retrieve("sym_sock", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(reg_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(char_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(block_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(pipe_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(sock_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&reg_link_stats);
    file_stats_destroy(&char_link_stats);
    file_stats_destroy(&block_link_stats);
    file_stats_destroy(&pipe_link_stats);
    file_stats_destroy(&sock_link_stats);
}

static void should_return_directory_file_stats_if_the_specified_files_are_symlinks_to_directories(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_DIR("dir", ".", ".."),
        MOCK_SYMLINK("sym_dir", "dir"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *dir_link_stats = file_stats_retrieve("sym_dir", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(dir_link_stats), FILE_TYPE_DIRECTORY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&dir_link_stats);
}

static void should_return_link_file_stats_if_the_specified_file_is_a_broken_symlink(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_BROKEN_LINK("brokenLink"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *broken_link_stats = file_stats_retrieve("brokenLink", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(broken_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&broken_link_stats);
}

static void should_return_link_file_stats_if_the_specified_file_is_a_looped_symlink(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_LOOP_LINK("loopedLink"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *looped_link_stats = file_stats_retrieve("loopedLink", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(looped_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&looped_link_stats);
}

static void should_return_the_correct_file_stats_if_the_specified_files_are_multi_hop_symlinks(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("file"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_SYMLINK("fileLink1", "file"),
        MOCK_SYMLINK("dirLink1", "dir"),
        MOCK_SYMLINK("fileLink2", "fileLink1"),
        MOCK_SYMLINK("dirLink2", "dirLink1"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *file_link_stats = file_stats_retrieve("fileLink2", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *dir_link_stats = file_stats_retrieve("dirLink2", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(file_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(dir_link_stats), FILE_TYPE_DIRECTORY);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&file_link_stats);
    file_stats_destroy(&dir_link_stats);
}

static void should_always_return_link_file_stats_when_retrieving_stats_without_following_symlinks(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("reg"),
        MOCK_DIR("dir", ".", ".."),
        MOCK_CHAR_DEVICE("char_device"),
        MOCK_BLOCK_DEVICE("block_device"),
        MOCK_FIFO("pipe"),
        MOCK_SOCKET("socket"),
        MOCK_SYMLINK("sym_reg", "reg"),
        MOCK_SYMLINK("sym_dir", "dir"),
        MOCK_SYMLINK("sym_char", "char_device"),
        MOCK_SYMLINK("sym_block", "block_device"),
        MOCK_SYMLINK("sym_pipe", "pipe"),
        MOCK_SYMLINK("sym_sock", "socket"),
        MOCK_BROKEN_LINK("brokenLink"),
        MOCK_LOOP_LINK("loopedLink"),
        MOCK_SYMLINK("regLink1", "reg"),
        MOCK_SYMLINK("dirLink1", "dir"),
        MOCK_SYMLINK("regLink2", "regLink1"),
        MOCK_SYMLINK("dirLink2", "dirLink1"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *reg_stats = file_stats_retrieve("reg", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *dir_stats = file_stats_retrieve("dir", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *charDev_stats = file_stats_retrieve("char_device", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *blockDev_stats = file_stats_retrieve("block_device", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *pipe_stats = file_stats_retrieve("pipe", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *socket_stats = file_stats_retrieve("socket", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symReg_stats = file_stats_retrieve("sym_reg", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symDir_stats = file_stats_retrieve("sym_dir", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symChar_stats = file_stats_retrieve("sym_char", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symBlock_stats = file_stats_retrieve("sym_block", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symPipe_stats = file_stats_retrieve("sym_pipe", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *symSocket_stats = file_stats_retrieve("sym_sock", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *broken_link_stats = file_stats_retrieve("brokenLink", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *looped_link_stats = file_stats_retrieve("loopedLink", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *multiReg_stats = file_stats_retrieve("regLink2", KEEP_SYMLINK, METADATA_BASIC);
    t_file_stats *multiDir_stats = file_stats_retrieve("dirLink2", KEEP_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_type(reg_stats), FILE_TYPE_REGULAR);
    CU_ASSERT_EQUAL(file_stats_get_type(dir_stats), FILE_TYPE_DIRECTORY);
    CU_ASSERT_EQUAL(file_stats_get_type(charDev_stats), FILE_TYPE_CHARDEVICE);
    CU_ASSERT_EQUAL(file_stats_get_type(blockDev_stats), FILE_TYPE_BLOCKDEVICE);
    CU_ASSERT_EQUAL(file_stats_get_type(pipe_stats), FILE_TYPE_FIFO);
    CU_ASSERT_EQUAL(file_stats_get_type(socket_stats), FILE_TYPE_SOCKET);
    CU_ASSERT_EQUAL(file_stats_get_type(symReg_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(symDir_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(symChar_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(symBlock_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(symPipe_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(symSocket_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(broken_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(looped_link_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(multiReg_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT_EQUAL(file_stats_get_type(multiDir_stats), FILE_TYPE_SYMLINK);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&reg_stats);
    file_stats_destroy(&dir_stats);
    file_stats_destroy(&charDev_stats);
    file_stats_destroy(&blockDev_stats);
    file_stats_destroy(&pipe_stats);
    file_stats_destroy(&socket_stats);
    file_stats_destroy(&symReg_stats);
    file_stats_destroy(&symDir_stats);
    file_stats_destroy(&symChar_stats);
    file_stats_destroy(&symBlock_stats);
    file_stats_destroy(&symPipe_stats);
    file_stats_destroy(&symSocket_stats);
    file_stats_destroy(&broken_link_stats);
    file_stats_destroy(&looped_link_stats);
    file_stats_destroy(&multiReg_stats);
    file_stats_destroy(&multiDir_stats);
}

static void should_return_zero_modification_date_when_a_NULL_file_stats_are_specified(void)
{
    const t_date date = file_stats_get_modification_date(NULL);

    CU_ASSERT_EQUAL(date.day, 0);
    CU_ASSERT_EQUAL(date.month, 0);
    CU_ASSERT_EQUAL(date.year, 0);
    CU_ASSERT_EQUAL(date.hour, 0);
    CU_ASSERT_EQUAL(date.minute, 0);
    CU_ASSERT_EQUAL(date.second, 0);
}

static void should_return_the_modification_date_for_a_file_and_directory(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_MODIFICATION_TIME(10, 5, 2024, 8, 9, 10)),
        MOCK_DIR_WITH_STATS("dir", NULL, MOCK_MODIFICATION_TIME(21, 11, 2023, 18, 19, 20)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *file_stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *directory_stats = file_stats_retrieve("dir", KEEP_SYMLINK, METADATA_BASIC);
    const t_date file_date = file_stats_get_modification_date(file_stats);
    const t_date directory_date = file_stats_get_modification_date(directory_stats);

    CU_ASSERT_EQUAL(file_date.timestamp, vfs_mock_make_timestamp(10, 5, 2024, 8, 9, 10));
    CU_ASSERT_EQUAL(directory_date.timestamp, vfs_mock_make_timestamp(21, 11, 2023, 18, 19, 20));
    CU_ASSERT_EQUAL(file_date.month, 0);
    CU_ASSERT_EQUAL(directory_date.month, 0);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&file_stats);
    file_stats_destroy(&directory_stats);
}

static void should_return_zero_blocks_when_a_NULL_file_stats_are_specified(void)
{
    CU_ASSERT_EQUAL(file_stats_get_blocks(NULL), 0);
}

static void should_return_the_allocated_blocks_for_a_file(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_BLOCKS(17)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_blocks(stats), 17);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_return_zero_device_numbers_for_NULL_stats(void)
{
    const t_device device = file_stats_get_device(NULL);

    CU_ASSERT_EQUAL(device.major, 0);
    CU_ASSERT_EQUAL(device.minor, 0);
}

static void should_return_major_and_minor_device_numbers(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_CHAR_DEVICE_WITH_STATS("char", MOCK_DEVICE(12, 34)),
        MOCK_BLOCK_DEVICE_WITH_STATS("block", MOCK_DEVICE(56, 78)),
        MOCK_FILE("regular"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *char_stats = file_stats_retrieve("char", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *block_stats = file_stats_retrieve("block", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *regular_stats = file_stats_retrieve("regular", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    const t_device char_device = file_stats_get_device(char_stats);
    const t_device block_device = file_stats_get_device(block_stats);
    const t_device regular_device = file_stats_get_device(regular_stats);

    CU_ASSERT_EQUAL(char_device.major, 12);
    CU_ASSERT_EQUAL(char_device.minor, 34);
    CU_ASSERT_EQUAL(block_device.major, 56);
    CU_ASSERT_EQUAL(block_device.minor, 78);
    CU_ASSERT_EQUAL(regular_device.major, 0);
    CU_ASSERT_EQUAL(regular_device.minor, 0);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&char_stats);
    file_stats_destroy(&block_stats);
    file_stats_destroy(&regular_stats);
}

static void should_return_zero_link_count_when_a_NULL_file_stats_are_specified(void)
{
    CU_ASSERT_EQUAL(file_stats_get_link_count(NULL), 0);
}

static void should_return_the_link_count_for_a_file_and_directory(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_HARDLINK_COUNT(3)),
        MOCK_DIR_WITH_STATS("dir", NULL, MOCK_HARDLINK_COUNT(4)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *file_stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *directory_stats = file_stats_retrieve("dir", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_link_count(file_stats), 3);
    CU_ASSERT_EQUAL(file_stats_get_link_count(directory_stats), 4);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&file_stats);
    file_stats_destroy(&directory_stats);
}

static void should_return_NULL_for_the_target_pointed_by_a_symlink_if_NULL_stats_are_passed(void)
{
    CU_ASSERT_PTR_NULL(file_stats_get_link_target(NULL));
}

static void should_return_false_for_target_retrieval_failed_if_NULL_stats_are_passed(void)
{
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(NULL));
}

static void should_return_NULL_for_the_target_pointed_by_a_symlink_if_stats_of_a_non_link_file_are_passed(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE("noLink"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("noLink", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_PTR_NULL(file_stats_get_link_target(stats));
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(stats));

    file_stats_destroy(&stats);
}

static void should_return_the_target_pointed_by_a_symlink(void)
{
    char long_target[LINK_BUFFER_SIZE + 1];
    for (size_t i = 0; i < LINK_BUFFER_SIZE; i++)
        long_target[i] = 'a';
    long_target[LINK_BUFFER_SIZE] = '\0';

    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE(long_target),
        MOCK_SYMLINK("link", long_target),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("link", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_STRING_EQUAL(file_stats_get_link_target(stats), long_target);
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(stats));

    file_stats_destroy(&stats);
}

static void should_return_true_for_target_retrieval_failed_if_readlink_fails(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_READ_SYM_LINK_ERROR(EACCES, "failingLink", "target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("failingLink", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_PTR_NULL(file_stats_get_link_target(stats));
    CU_ASSERT_TRUE(file_stats_target_retrieval_failed(stats));
    CU_ASSERT(verify_that_no_error_was_printed());
    errno = ENOENT;
    file_stats_report_target_error(stats, "failingLink");
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot read symbolic link '%s': %s\n",
        "failingLink", strerror(EACCES)
    ));

    file_stats_destroy(&stats);
}

static void should_return_NULL_for_the_author_if_NULL_stats_are_passed(void)
{
    CU_ASSERT_PTR_NULL(file_stats_get_author(NULL));
}

static void should_return_the_author_of_a_file(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_AUTHOR("alice")),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_STRING_EQUAL(file_stats_get_author(stats), "alice");
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_return_the_author_id_if_the_author_is_not_found(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_UID(12345)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_STRING_EQUAL(file_stats_get_author(stats), "12345");

    file_stats_destroy(&stats);
}

static void should_return_NULL_for_the_group_if_NULL_stats_are_passed(void)
{
    CU_ASSERT_PTR_NULL(file_stats_get_group(NULL));
}

static void should_return_the_group_of_a_file(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_GROUP("developers")),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("file", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_STRING_EQUAL(file_stats_get_group(stats), "developers");
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_return_the_group_id_if_the_group_is_not_found(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_GID(12345)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("file", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_STRING_EQUAL(file_stats_get_group(stats), "12345");

    file_stats_destroy(&stats);
}

static void should_return_zero_size_when_a_NULL_file_stats_are_specified(void)
{
    CU_ASSERT_EQUAL(file_stats_get_size(NULL), 0);
}

static void should_return_the_size_for_a_file_and_directory(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", MOCK_SIZE(12345)),
        MOCK_DIR_WITH_STATS("dir", NULL, MOCK_SIZE(67890)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *file_stats = file_stats_retrieve("file", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC);
    t_file_stats *directory_stats = file_stats_retrieve("dir", KEEP_SYMLINK, METADATA_BASIC);

    CU_ASSERT_EQUAL(file_stats_get_size(file_stats), 12345);
    CU_ASSERT_EQUAL(file_stats_get_size(directory_stats), 67890);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&file_stats);
    file_stats_destroy(&directory_stats);
}

static void should_return_NULL_when_an_error_accessing_a_file_occurs(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(EACCES, "noPermissions"),
        MOCK_FILE_ACCESS_ERROR(EFAULT, "badAddress"),
        MOCK_FILE_ACCESS_ERROR(ELOOP, "symlinkLoop"),
        MOCK_FILE_ACCESS_ERROR(ENAMETOOLONG, "nameTooLong"),
        MOCK_FILE_ACCESS_ERROR(ENOENT, "nonExisting"),
        MOCK_FILE_ACCESS_ERROR(ENOMEM, "noMemory"),
        MOCK_FILE_ACCESS_ERROR(ENOTDIR, "notADirectory"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    CU_ASSERT_PTR_NULL(file_stats_retrieve("noPermissions", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("badAddress", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("symlinkLoop", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("nameTooLong", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("nonExisting", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("noMemory", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("notADirectory", FOLLOW_DIRECTORY_SYMLINK, METADATA_BASIC));
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n",
        "noPermissions", strerror(EACCES),
        "badAddress", strerror(EFAULT),
        "symlinkLoop", strerror(ELOOP),
        "nameTooLong", strerror(ENAMETOOLONG),
        "nonExisting", strerror(ENOENT),
        "noMemory", strerror(ENOMEM),
        "notADirectory", strerror(ENOTDIR)
    ));
}

static void should_return_NULL_when_an_error_accessing_a_file_without_following_symlinks_occurs(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_ACCESS_ERROR(EACCES, "noPermissions"),
        MOCK_FILE_ACCESS_ERROR(EFAULT, "badAddress"),
        MOCK_FILE_ACCESS_ERROR(ENAMETOOLONG, "nameTooLong"),
        MOCK_FILE_ACCESS_ERROR(ENOENT, "nonExisting"),
        MOCK_FILE_ACCESS_ERROR(ENOMEM, "noMemory"),
        MOCK_FILE_ACCESS_ERROR(ENOTDIR, "notADirectory"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    CU_ASSERT_PTR_NULL(file_stats_retrieve("noPermissions", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("badAddress", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("nameTooLong", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("nonExisting", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("noMemory", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT_PTR_NULL(file_stats_retrieve("notADirectory", KEEP_SYMLINK, METADATA_BASIC));
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n"
        "ft_ls: cannot access '%s': %s\n",
        "noPermissions", strerror(EACCES),
        "badAddress", strerror(EFAULT),
        "nameTooLong", strerror(ENAMETOOLONG),
        "nonExisting", strerror(ENOENT),
        "noMemory", strerror(ENOMEM),
        "notADirectory", strerror(ENOTDIR)
    ));
}

static void should_return_NULL_when_an_error_reading_symbolic_links_occurs(void)
{
    const t_vfs_mock_entry vfs[] = {
        MOCK_READ_SYM_LINK_ERROR(EACCES, "failingLink", "target"),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);

    t_file_stats *stats = file_stats_retrieve("failingLink", KEEP_SYMLINK, METADATA_WITH_OWNER);

    const char *target = file_stats_get_link_target(stats);
    const char *retried_target = file_stats_get_link_target(stats);

    CU_ASSERT_PTR_NULL(target);
    CU_ASSERT_PTR_NULL(retried_target);
    file_stats_report_target_error(stats, "failingLink");
    CU_ASSERT(verify_that_the_error_printed_is(
        "ft_ls: cannot read symbolic link '%s': %s\n",
        "failingLink", strerror(EACCES)
    ));

    file_stats_destroy(&stats);
}

static void should_retain_access_and_modification_dates_with_nanoseconds(void)
{
    const time_t accessed = vfs_mock_make_timestamp(10, 5, 2024, 8, 9, 10);
    const time_t modified = vfs_mock_make_timestamp(21, 11, 2023, 18, 19, 20);
    const t_vfs_mock_entry vfs[] = {
        MOCK_FILE_WITH_STATS("file", .stats.st_atim = { accessed, 123 }, .stats.st_mtim = { modified, 456 }),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(vfs);
    t_file_stats *stats = file_stats_retrieve("file", KEEP_SYMLINK, METADATA_BASIC);

    const t_date access_date = file_stats_get_access_date(stats);
    const t_date modification_date = file_stats_get_modification_date(stats);

    CU_ASSERT_EQUAL(access_date.timestamp, accessed);
    CU_ASSERT_EQUAL(access_date.month, 0);
    CU_ASSERT_EQUAL(access_date.nanoseconds, 123);
    CU_ASSERT_EQUAL(modification_date.timestamp, modified);
    CU_ASSERT_EQUAL(modification_date.nanoseconds, 456);
    CU_ASSERT(verify_that_no_error_was_printed());

    file_stats_destroy(&stats);
}

static void should_cache_colliding_identities_and_failed_acl_lookups(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_FILE_WITH_STATS("first", MOCK_UID(9000), MOCK_GID(9000)),
        MOCK_FILE_WITH_STATS("collision", MOCK_UID(9256), MOCK_GID(9256)),
        MOCK_ENTRY_WITH_STATS("repeated", DEFAULT_FILE_MODE, NULL, NULL,
            ((t_vfs_mock_errors){ .lgetxattr_errno = EIO }), MOCK_UID(9000), MOCK_GID(9000)),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(tree);
    identity_clear();
    t_file_stats *first = file_stats_retrieve("first", KEEP_SYMLINK, METADATA_WITH_OWNER);
    t_file_stats *collision = file_stats_retrieve("collision", KEEP_SYMLINK, METADATA_WITH_OWNER);
    trace_start();
    t_file_stats *repeated = file_stats_retrieve("repeated", KEEP_SYMLINK, METADATA_WITH_OWNER);

    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(first));
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(collision));
    CU_ASSERT_FALSE(file_stats_target_retrieval_failed(repeated));
    CU_ASSERT_EQUAL(file_stats_get_acl_type(repeated), FILE_ACL_UNKNOWN);
    CU_ASSERT(verify_that_no_error_was_printed());
    CU_ASSERT_STRING_EQUAL(trace_finish(), "lstat repeated\nlgetxattr repeated\nattribute system.posix_acl_access\n");
    CU_ASSERT_STRING_EQUAL(file_stats_get_author(collision), "9256");
    CU_ASSERT_STRING_EQUAL(file_stats_get_group(first), "9000");
    CU_ASSERT_PTR_EQUAL(file_stats_get_author(first), file_stats_get_author(repeated));
    CU_ASSERT_PTR_EQUAL(file_stats_get_group(first), file_stats_get_group(repeated));
    file_stats_destroy(&repeated);
    file_stats_destroy(&collision);
    file_stats_destroy(&first);
}

static void should_distinguish_unrecognized_file_modes_from_missing_stats(void)
{
    const t_vfs_mock_entry tree[] = {
        MOCK_ENTRY("unknown", 0644, NULL, NULL, NO_ERRORS),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(tree);
    t_file_stats *stats = file_stats_retrieve("unknown", KEEP_SYMLINK, METADATA_BASIC);
    CU_ASSERT_PTR_NOT_NULL(stats);
    CU_ASSERT_EQUAL(file_stats_get_type(stats), FILE_TYPE_UNKNOWN);
    CU_ASSERT_FALSE(file_stats_is_valid(stats));
    CU_ASSERT(verify_that_no_error_was_printed());
    file_stats_destroy(&stats);
}

static void should_return_neutral_metadata_for_missing_stats(void)
{
    CU_ASSERT_EQUAL(file_stats_get_acl_type(NULL), FILE_ACL_UNKNOWN);
    CU_ASSERT_EQUAL(file_stats_get_access_date(NULL).timestamp, 0);
    CU_ASSERT_FALSE(file_stats_is_valid(NULL));
}

static void should_prefer_a_directory_default_acl_over_selinux_after_denied_access_acl(void)
{
    const t_vfs_mock_xattr attributes[] = {
        { .name = "system.posix_acl_access", .error = EACCES },
        { .name = "system.posix_acl_default", .size = 1 },
        { .name = "security.selinux", .size = 1 },
        { .name = NULL }
    };
    const t_vfs_mock_entry tree[] = {
        MOCK_DIR_WITH_STATS("dir", NULL, .xattrs = attributes),
        MOCK_NULL_TERMINATOR()
    };
    vfs_mock_setup(tree);
    t_file_stats *stats = file_stats_retrieve("dir", KEEP_SYMLINK, METADATA_WITH_OWNER);
    CU_ASSERT_EQUAL(file_stats_get_acl_type(stats), FILE_ACL_REAL);
    CU_ASSERT(verify_that_no_error_was_printed());
    file_stats_destroy(&stats);
}

static void should_resolve_user_and_group_ids_independently_after_clearing_identities(void)
{
    CU_ASSERT_STRING_EQUAL(identity_get_author(1000), "alice");
    CU_ASSERT_STRING_EQUAL(identity_get_group(1000), "developers");
    identity_clear();
    CU_ASSERT_STRING_EQUAL(identity_get_group(1001), "1001");
    CU_ASSERT_STRING_EQUAL(identity_get_author(1001), "bob");
    CU_ASSERT_STRING_EQUAL(identity_get_author(1000), "alice");
    CU_ASSERT_STRING_EQUAL(identity_get_group(1000), "developers");
}

void register_file_stats_suite(void)
{
    const CU_pSuite suite = CU_add_suite_with_setup_and_teardown(SUITE_NAME, NULL, NULL, test_setup, NULL);

    if (suite != NULL)
    {
        CU_add_test(suite, "prefer a directory default acl over selinux after denied access acl", should_prefer_a_directory_default_acl_over_selinux_after_denied_access_acl);
        CU_add_test(suite, "resolve user and group ids independently after clearing identities", should_resolve_user_and_group_ids_independently_after_clearing_identities);
        CU_add_test(suite, "distinguish unrecognized file modes from missing stats", should_distinguish_unrecognized_file_modes_from_missing_stats);
        CU_add_test(suite, "return neutral metadata for missing stats", should_return_neutral_metadata_for_missing_stats);
        CU_add_test(suite, "cached collisions and ACL failure", should_cache_colliding_identities_and_failed_acl_lookups);
        CU_add_test(suite, "should_retain_access_and_modification_dates_with_nanoseconds", should_retain_access_and_modification_dates_with_nanoseconds);
        CU_add_test(suite, "should_create_file_stats_correctly", should_create_file_stats_correctly);
        CU_add_test(suite, "should_detect_the_acl_type_for_each_file", should_detect_the_acl_type_for_each_file);
        CU_add_test(suite, "should_detect_default_posix_acl_and_probe_selinux_when_xattrs_are_unsupported", should_detect_default_posix_acl_and_probe_selinux_when_xattrs_are_unsupported);
        CU_add_test(suite, "should_only_check_selinux_attributes_for_symlinks", should_only_check_selinux_attributes_for_symlinks);
        CU_add_test(suite, "should_classify_acl_retrieval_errors", should_classify_acl_retrieval_errors);
        CU_add_test(suite, "skip ACL queries when all applicable file attributes are unsupported", should_skip_acl_queries_on_the_same_device_after_all_file_attributes_are_unsupported);
        CU_add_test(suite, "skip ACL queries only on the last unsupported device", should_only_skip_acl_queries_on_the_last_unsupported_device);
        CU_add_test(suite, "keep querying when ACL attributes are present or fail for other reasons", should_keep_querying_acls_after_an_attribute_is_present_or_fails_for_another_reason);
        CU_add_test(suite, "skip cached ACL queries for symlinks without recording their failures", should_skip_cached_acl_queries_for_symlinks_without_recording_their_failures);
        CU_add_test(suite, "query a symlink on a different device from its cached target", should_query_a_symlink_on_a_different_device_from_its_cached_target);
        CU_add_test(suite, "query ACLs only after successfully retrieving stats for a long listing", should_only_query_acls_after_successfully_retrieving_stats_for_a_long_listing);
        CU_add_test(suite, "should_return_NULL_when_creating_file_stats_with_an_empty_path", should_return_NULL_when_creating_file_stats_with_an_empty_path);
        CU_add_test(suite, "should_return_NULL_when_creating_file_stats_with_a_NULL_path", should_return_NULL_when_creating_file_stats_with_a_NULL_path);
        CU_add_test(suite, "should_destroy_file_stats_correctly", should_destroy_file_stats_correctly);
        CU_add_test(suite, "should_not_fail_to_destroy_file_stats_if_a_NULL_pointer_is_passed", should_not_fail_to_destroy_file_stats_if_a_NULL_pointer_is_passed);
        CU_add_test(suite, "should_not_fail_to_destroy_file_stats_if_a_NULL_file_stats_is_passed", should_not_fail_to_destroy_file_stats_if_a_NULL_file_stats_is_passed);
        CU_add_test(suite, "should_return_zero_permissions_when_a_NULL_file_stats_are_specified", should_return_zero_permissions_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_permissions_for_a_file_and_directory", should_return_permissions_for_a_file_and_directory);
        CU_add_test(suite, "should_return_unknown_file_type_when_a_NULL_file_stats_are_specified", should_return_unknown_file_type_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_the_file_stats_of_the_specified_non_link_files", should_return_the_file_stats_of_the_specified_non_link_files);
        CU_add_test(suite, "should_return_link_file_stats_if_the_specified_files_are_symlinks_to_non_directories", should_return_link_file_stats_if_the_specified_files_are_symlinks_to_non_directories);
        CU_add_test(suite, "should_return_directory_file_stats_if_the_specified_files_are_symlinks_to_directories", should_return_directory_file_stats_if_the_specified_files_are_symlinks_to_directories);
        CU_add_test(suite, "should_return_link_file_stats_if_the_specified_file_is_a_broken_symlink", should_return_link_file_stats_if_the_specified_file_is_a_broken_symlink);
        CU_add_test(suite, "should_return_link_file_stats_if_the_specified_file_is_a_looped_symlink", should_return_link_file_stats_if_the_specified_file_is_a_looped_symlink);
        CU_add_test(suite, "should_return_the_correct_file_stats_if_the_specified_files_are_multi_hop_symlinks", should_return_the_correct_file_stats_if_the_specified_files_are_multi_hop_symlinks);
        CU_add_test(suite, "should_always_return_link_file_stats_when_retrieving_stats_without_following_symlinks", should_always_return_link_file_stats_when_retrieving_stats_without_following_symlinks);
        CU_add_test(suite, "should_return_zero_modification_date_when_a_NULL_file_stats_are_specified", should_return_zero_modification_date_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_the_modification_date_for_a_file_and_directory", should_return_the_modification_date_for_a_file_and_directory);
        CU_add_test(suite, "should_return_zero_blocks_when_a_NULL_file_stats_are_specified", should_return_zero_blocks_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_the_allocated_blocks_for_a_file", should_return_the_allocated_blocks_for_a_file);
        CU_add_test(suite, "should_return_zero_device_numbers_for_NULL_stats", should_return_zero_device_numbers_for_NULL_stats);
        CU_add_test(suite, "should_return_major_and_minor_device_numbers", should_return_major_and_minor_device_numbers);
        CU_add_test(suite, "should_return_zero_link_count_when_a_NULL_file_stats_are_specified", should_return_zero_link_count_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_the_link_count_for_a_file_and_directory", should_return_the_link_count_for_a_file_and_directory);
        CU_add_test(suite, "should_return_NULL_for_the_target_pointed_by_a_symlink_if_NULL_stats_are_passed", should_return_NULL_for_the_target_pointed_by_a_symlink_if_NULL_stats_are_passed);
        CU_add_test(suite, "should_return_false_for_target_retrieval_failed_if_NULL_stats_are_passed", should_return_false_for_target_retrieval_failed_if_NULL_stats_are_passed);
        CU_add_test(suite, "should_return_NULL_for_the_target_pointed_by_a_symlink_if_stats_of_a_non_link_file_are_passed", should_return_NULL_for_the_target_pointed_by_a_symlink_if_stats_of_a_non_link_file_are_passed);
        CU_add_test(suite, "should_return_the_target_pointed_by_a_symlink", should_return_the_target_pointed_by_a_symlink);
        CU_add_test(suite, "should_return_true_for_target_retrieval_failed_if_readlink_fails", should_return_true_for_target_retrieval_failed_if_readlink_fails);
        CU_add_test(suite, "should_return_NULL_for_the_author_if_NULL_stats_are_passed", should_return_NULL_for_the_author_if_NULL_stats_are_passed);
        CU_add_test(suite, "should_return_the_author_of_a_file", should_return_the_author_of_a_file);
        CU_add_test(suite, "should_return_the_author_id_if_the_author_is_not_found", should_return_the_author_id_if_the_author_is_not_found);
        CU_add_test(suite, "should_return_NULL_for_the_group_if_NULL_stats_are_passed", should_return_NULL_for_the_group_if_NULL_stats_are_passed);
        CU_add_test(suite, "should_return_the_group_of_a_file", should_return_the_group_of_a_file);
        CU_add_test(suite, "should_return_the_group_id_if_the_group_is_not_found", should_return_the_group_id_if_the_group_is_not_found);
        CU_add_test(suite, "should_return_zero_size_when_a_NULL_file_stats_are_specified", should_return_zero_size_when_a_NULL_file_stats_are_specified);
        CU_add_test(suite, "should_return_the_size_for_a_file_and_directory", should_return_the_size_for_a_file_and_directory);
        CU_add_test(suite, "should_return_NULL_when_an_error_accessing_a_file_occurs", should_return_NULL_when_an_error_accessing_a_file_occurs);
        CU_add_test(suite, "should_return_NULL_when_an_error_accessing_a_file_without_following_symlinks_occurs", should_return_NULL_when_an_error_accessing_a_file_without_following_symlinks_occurs);
        CU_add_test(suite, "should_return_NULL_when_an_error_reading_symbolic_links_occurs", should_return_NULL_when_an_error_reading_symbolic_links_occurs);
    }
}
