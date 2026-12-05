#pragma once

#include <time.h>
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysmacros.h>

typedef struct s_vfs_mock_errors
{
    unsigned int entry_idx;
    int stat_errno;
    int lstat_errno;
    int opendir_errno;
    int readdir_errno;
    int closedir_errno;
    int readlink_errno;
    int lgetxattr_errno;
} t_vfs_mock_errors;

typedef struct s_vfs_mock_xattr
{
    const char *name;
    const void *value;
    size_t size;
    int error;
} t_vfs_mock_xattr;

typedef struct s_vfs_mock_entry
{
    const char *path;
    struct stat stats;
    const char * const *entries;
    const char *target;
    const char *author;
    const char *group;
    const t_vfs_mock_xattr *xattrs;
    int unknown_directory_type;
    t_vfs_mock_errors errors;
} t_vfs_mock_entry;

#define DEFAULT_FILE_MODE       (S_IFREG | 0644)
#define DEFAULT_DIR_MODE        (S_IFDIR | 0755)
#define DEFAULT_SYMLINK_MODE    (S_IFLNK | 0777)
#define DEFAULT_BLOCK_MODE      (S_IFBLK | 0660)
#define DEFAULT_CHAR_MODE       (S_IFCHR | 0660)
#define DEFAULT_SOCKET_MODE     (S_IFSOCK | 0777)
#define DEFAULT_FIFO_MODE       (S_IFIFO | 0664)
#define DEFAULT_HARDLINK_COUNT  1
#define DEFAULT_UID             0
#define DEFAULT_GID             0
#define DEFAULT_SIZE            1024
#define DEFAULT_MODIFICATION_TIME 0

#define MOCK_BLOCKS(value)                                              .stats.st_blocks = (value)
#define MOCK_HARDLINK_COUNT(value)                                      .stats.st_nlink = (value)
#define MOCK_UID(value)                                                 .stats.st_uid = (value)
#define MOCK_GID(value)                                                 .stats.st_gid = (value)
#define MOCK_AUTHOR(name)                                               .author = (name)
#define MOCK_GROUP(name)                                                .group = (name)
#define MOCK_SIZE(value)                                                .stats.st_size = (value)
#define MOCK_DEVICE(major_value, minor_value)                           .stats.st_rdev = makedev((major_value), (minor_value))
#define MOCK_MODIFICATION_TIME(day, month, year, hour, minute, second)  .stats.st_mtim.tv_sec = vfs_mock_make_timestamp((day), (month), (year), (hour), (minute), (second))
#define MOCK_ACCESS_TIME(day, month, year, hour, minute, second)        .stats.st_atim.tv_sec = vfs_mock_make_timestamp((day), (month), (year), (hour), (minute), (second))

#define NO_ERRORS ((t_vfs_mock_errors){ 0 })
#define MOCK_ENTRY(path_value, mode_value, entries_value, target_value, errors_value) \
    { \
        .path = (path_value), \
        .stats = { .st_mode = (mode_value) }, \
        .entries = (entries_value), \
        .target = (target_value), \
        .errors = errors_value \
    }

#define MOCK_ENTRY_WITH_STATS(path_value, mode_value, entries_value, target_value, errors_value, ...) \
    { \
        .path = (path_value), \
        .stats.st_mode = (mode_value), \
        __VA_ARGS__, \
        .entries = (entries_value), \
        .target = (target_value), \
        .errors = errors_value \
    }

#define MOCK_FILE(p)                    MOCK_ENTRY((p), DEFAULT_FILE_MODE, NULL, NULL, NO_ERRORS)
#define MOCK_DIR(p, ...)                MOCK_ENTRY((p), DEFAULT_DIR_MODE, ((const char *[]){ __VA_ARGS__, NULL }), NULL, NO_ERRORS)
#define MOCK_SYMLINK(p, link_target)    MOCK_ENTRY((p), DEFAULT_SYMLINK_MODE, NULL, (link_target), NO_ERRORS)
#define MOCK_BLOCK_DEVICE(p)            MOCK_ENTRY((p), DEFAULT_BLOCK_MODE, NULL, NULL, NO_ERRORS)
#define MOCK_CHAR_DEVICE(p)             MOCK_ENTRY((p), DEFAULT_CHAR_MODE, NULL, NULL, NO_ERRORS)
#define MOCK_SOCKET(p)                  MOCK_ENTRY((p), DEFAULT_SOCKET_MODE, NULL, NULL, NO_ERRORS)
#define MOCK_FIFO(p)                    MOCK_ENTRY((p), DEFAULT_FIFO_MODE, NULL, NULL, NO_ERRORS)
#define MOCK_NULL_TERMINATOR()          MOCK_ENTRY(NULL, 0, NULL, NULL, NO_ERRORS)

#define MOCK_FILE_WITH_STATS(p, ...)                    MOCK_ENTRY_WITH_STATS((p), DEFAULT_FILE_MODE, NULL, NULL, NO_ERRORS, __VA_ARGS__)
#define MOCK_DIR_WITH_STATS(p, dir_entries, ...)        MOCK_ENTRY_WITH_STATS((p), DEFAULT_DIR_MODE, (dir_entries), NULL, NO_ERRORS, __VA_ARGS__)
#define MOCK_SYMLINK_WITH_STATS(p, link_target, ...)    MOCK_ENTRY_WITH_STATS((p), DEFAULT_SYMLINK_MODE, NULL, (link_target), NO_ERRORS, __VA_ARGS__)
#define MOCK_BLOCK_DEVICE_WITH_STATS(p, ...)            MOCK_ENTRY_WITH_STATS((p), DEFAULT_BLOCK_MODE, NULL, NULL, NO_ERRORS, __VA_ARGS__)
#define MOCK_CHAR_DEVICE_WITH_STATS(p, ...)             MOCK_ENTRY_WITH_STATS((p), DEFAULT_CHAR_MODE, NULL, NULL, NO_ERRORS, __VA_ARGS__)
#define MOCK_FIFO_WITH_STATS(p, ...)                    MOCK_ENTRY_WITH_STATS((p), DEFAULT_FIFO_MODE, NULL, NULL, NO_ERRORS, __VA_ARGS__)
#define MOCK_SOCKET_WITH_STATS(p, ...)                  MOCK_ENTRY_WITH_STATS((p), DEFAULT_SOCKET_MODE, NULL, NULL, NO_ERRORS, __VA_ARGS__)

#define MOCK_FILE_ACCESS_ERROR(err, p)                  MOCK_ENTRY((p), S_IFREG | 0644, NULL, NULL, ((t_vfs_mock_errors){ .stat_errno = (err), .lstat_errno = (err) }))
#define MOCK_DIR_ACCESS_ERROR(err, p, ...)              MOCK_ENTRY((p), S_IFDIR | 0755, ((const char *[]){ __VA_ARGS__, NULL }), NULL, ((t_vfs_mock_errors){ .stat_errno = (err), .lstat_errno = (err) }))
#define MOCK_BROKEN_LINK(p)                             MOCK_ENTRY((p), S_IFLNK | 0755, NULL, NULL, ((t_vfs_mock_errors){ .stat_errno = ENOENT }))
#define MOCK_LOOP_LINK(p)                               MOCK_ENTRY((p), S_IFLNK | 0755, NULL, NULL, ((t_vfs_mock_errors){ .stat_errno = ELOOP }))
#define MOCK_DIR_OPEN_ERROR(err, p, ...)                MOCK_ENTRY((p), S_IFDIR | 0755, ((const char *[]){ __VA_ARGS__, NULL }), NULL, ((t_vfs_mock_errors){ .opendir_errno = (err) }))
#define MOCK_DIR_READ_ERROR(p, entry_error_idx, ...)    MOCK_ENTRY((p), S_IFDIR | 0755, ((const char *[]){ __VA_ARGS__, NULL }), NULL, ((t_vfs_mock_errors){ .entry_idx = (entry_error_idx), .readdir_errno = EBADF }))
#define MOCK_DIR_CLOSE_ERROR(p, ...)                    MOCK_ENTRY((p), S_IFDIR | 0755, ((const char *[]){ __VA_ARGS__, NULL }), NULL, ((t_vfs_mock_errors){ .closedir_errno = EBADF }))
#define MOCK_READ_SYM_LINK_ERROR(err, p, link_target)   MOCK_ENTRY((p), S_IFLNK | 0777, NULL, (link_target), ((t_vfs_mock_errors){ .readlink_errno = (err) }))
#define MOCK_LGETXATTR_ERROR(err, p)                    MOCK_ENTRY((p), DEFAULT_FILE_MODE, NULL, NULL, ((t_vfs_mock_errors){ .lgetxattr_errno = (err) }))

#define MOCK_NO_ACL_XATTRS                              NULL
#define MOCK_REAL_ACL_XATTRS                            ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .size = 1 }, { .name = NULL } })
#define MOCK_DEFAULT_ACL_XATTRS                         ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_default", .size = 1 }, { .name = NULL } })
#define MOCK_SELINUX_ACL_XATTRS                         ((const t_vfs_mock_xattr[]){ { .name = "security.selinux", .size = 1 }, { .name = NULL } })
#define MOCK_UNKNOWN_ACL_XATTRS(err)                    ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .error = (err) }, { .name = NULL } })
#define MOCK_UNKNOWN_WITH_SELINUX_ACL_XATTRS(err)       ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .error = (err) }, { .name = "security.selinux", .size = 1 }, { .name = NULL } })
#define MOCK_UNSUPPORTED_ACL_XATTRS                     ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .error = EOPNOTSUPP }, { .name = NULL } })
#define MOCK_UNSUPPORTED_POSIX_WITH_SELINUX_XATTRS      ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .error = EOPNOTSUPP }, { .name = "security.selinux", .size = 1 }, { .name = NULL } })
#define MOCK_SYMLINK_SELINUX_XATTRS                     ((const t_vfs_mock_xattr[]){ { .name = "system.posix_acl_access", .error = EIO }, { .name = "system.posix_acl_default", .error = EIO }, { .name = "security.selinux", .size = 1 }, { .name = NULL } })

#define MOCK_FILE_NO_ACL(p)                             MOCK_FILE((p))
#define MOCK_FILE_REAL_ACL(p)                           MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_REAL_ACL_XATTRS)
#define MOCK_FILE_SELINUX_ACL(p)                        MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_SELINUX_ACL_XATTRS)
#define MOCK_FILE_UNKNOWN_ACL(p, err)                   MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_UNKNOWN_ACL_XATTRS((err)))
#define MOCK_FILE_UNKNOWN_WITH_SELINUX_ACL(p, err)      MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_UNKNOWN_WITH_SELINUX_ACL_XATTRS((err)))
#define MOCK_FILE_UNSUPPORTED_ACL(p)                    MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_UNSUPPORTED_ACL_XATTRS)
#define MOCK_FILE_UNSUPPORTED_WITH_SELINUX_ACL(p)       MOCK_FILE_WITH_STATS((p), .xattrs = MOCK_UNSUPPORTED_POSIX_WITH_SELINUX_XATTRS)
#define MOCK_CHAR_DEVICE_SELINUX_ACL(p)                 MOCK_CHAR_DEVICE_WITH_STATS((p), .xattrs = MOCK_SELINUX_ACL_XATTRS)
#define MOCK_DIR_REAL_ACL(p)                            MOCK_DIR_WITH_STATS((p), NULL, .xattrs = MOCK_REAL_ACL_XATTRS)
#define MOCK_DIR_REAL_ACL_WITH_ENTRIES(p, ...)          MOCK_DIR_WITH_STATS((p), ((const char *[]){ __VA_ARGS__, NULL }), .xattrs = MOCK_REAL_ACL_XATTRS)
#define MOCK_DIR_DEFAULT_ACL(p)                         MOCK_DIR_WITH_STATS((p), NULL, .xattrs = MOCK_DEFAULT_ACL_XATTRS)
#define MOCK_DIR_DEFAULT_ACL_WITH_ENTRIES(p, ...)       MOCK_DIR_WITH_STATS((p), ((const char *[]){ __VA_ARGS__, NULL }), .xattrs = MOCK_DEFAULT_ACL_XATTRS)
#define MOCK_DIR_SELINUX_ACL(p)                         MOCK_DIR_WITH_STATS((p), NULL, .xattrs = MOCK_SELINUX_ACL_XATTRS)
#define MOCK_DIR_SELINUX_ACL_WITH_ENTRIES(p, ...)       MOCK_DIR_WITH_STATS((p), ((const char *[]){ __VA_ARGS__, NULL }), .xattrs = MOCK_SELINUX_ACL_XATTRS)
#define MOCK_SYMLINK_SELINUX_ACL(p, target)             MOCK_SYMLINK_WITH_STATS((p), (target), .xattrs = MOCK_SYMLINK_SELINUX_XATTRS)

#define MOCK_ISATTY(fd, result)                         isatty_mock_setup((fd), (result))
#define MOCK_STDOUT_IS_TTY()                            MOCK_ISATTY(1, 1)
#define MOCK_STDOUT_IS_NOT_TTY()                        MOCK_ISATTY(1, 0)
#define MOCK_TERMINAL_COLUMNS(columns)                  ioctl_mock_setup_columns((columns))

void vfs_mock_setup(const t_vfs_mock_entry *entries);
const t_vfs_mock_entry *find_vfs_entry(const char *path);
int vfs_mock_resolve_author(const char *author, uid_t *uid);
int vfs_mock_resolve_group(const char *group, gid_t *gid);
const char *vfs_mock_author_name(uid_t uid);
const char *vfs_mock_group_name(gid_t gid);
time_t vfs_mock_make_timestamp(int day, int month, int year, int hour, int minute, int second);
void vfs_mock_reset(void);

int isatty_mock(int fd);
void isatty_mock_setup(int fd, int result);
void isatty_mock_reset(void);

int ioctl_mock(int fd, unsigned long request, ...);
void ioctl_mock_setup_columns(unsigned short columns);
void ioctl_mock_fail(void);
void ioctl_mock_reset(void);
void fail_output_flush(void);

int output_contains(const char *text);
int verify_that_the_output_printed_is(const char *str, ...);
int verify_that_the_error_printed_is(const char *str, ...);
int verify_that_no_output_was_printed(void);
int verify_that_no_error_was_printed(void);
void reset_printing_buffer(void);

void trace_start(void);
void trace_call(const char *operation, const char *argument);
const char *trace_finish(void);
