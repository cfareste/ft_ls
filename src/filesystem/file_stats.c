#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/xattr.h>
#include <unistd.h>
#include "libft.h"
#include "file_stats.h"
#include "identity.h"
#include "error_reporter.h"

#define STATS_RETRIEVAL_ERROR (-1)
#define STATS_RETRIEVAL_SUCCESS 0
#define ACCESS_ACL_NAME "system.posix_acl_access"
#define DEFAULT_ACL_NAME "system.posix_acl_default"
#define SELINUX_NAME "security.selinux"
#define DEFAULT_TARGET_BUFFER_SIZE 128
#define TARGET_BUFFER_GROWTH 2
#define MAX_SAFE_TARGET_BUFFER_SIZE ((SIZE_MAX - 1) / TARGET_BUFFER_GROWTH)

struct s_file_stats
{
    t_file_metadata metadata;
    int owns_identities;
    int target_error;
};

typedef enum e_acl_xattr_status
{
    ACL_XATTR_PRESENT,
    ACL_XATTR_ABSENT,
    ACL_XATTR_UNKNOWN_CONTINUE,
    ACL_XATTR_UNKNOWN_STOP
} t_acl_xattr_status;

enum e_acl_attribute_index
{
    ACCESS_ACL,
    DEFAULT_ACL,
    SELINUX,
    ACL_ATTRIBUTE_COUNT
};

typedef struct s_acl_attribute
{
    const char *name;
    t_file_acl_type present;
} t_acl_attribute;

static const t_acl_attribute attributes[ACL_ATTRIBUTE_COUNT] = {
    [ACCESS_ACL] = {
        .name = ACCESS_ACL_NAME,
        .present = FILE_ACL_REAL
    },
    [DEFAULT_ACL] = {
        .name = DEFAULT_ACL_NAME,
        .present = FILE_ACL_REAL
    },
    [SELINUX] = {
        .name = SELINUX_NAME,
        .present = FILE_ACL_SELINUX_ONLY
    }
};

static int should_retrieve_file_stats_without_following_symlinks(const int retrieve_error, const struct stat *stats)
{
    return retrieve_error == -1
            ? (errno == ENOENT || errno == ELOOP)
            : !S_ISDIR(stats->st_mode);
}

static int handle_retrieve_error(const int retrieve_error, const char *file_path)
{
    if (retrieve_error != -1)
        return STATS_RETRIEVAL_SUCCESS;

    report_access_file_error(file_path);
    return STATS_RETRIEVAL_ERROR;
}

static int retrieve_basic_metadata(const char *path, const t_symlink_policy links, struct stat *stats)
{
    if (links == KEEP_SYMLINK)
        return handle_retrieve_error(lstat(path, stats), path);

    int error = stat(path, stats);
    if (links == FOLLOW_TARGET_SILENTLY)
        return error;
    if (should_retrieve_file_stats_without_following_symlinks(error, stats))
        error = lstat(path, stats);
    return handle_retrieve_error(error, path);
}

static t_file_type get_file_type(const mode_t mode)
{
    if (S_ISREG(mode))
        return FILE_TYPE_REGULAR;
    if (S_ISDIR(mode))
        return FILE_TYPE_DIRECTORY;
    if (S_ISCHR(mode))
        return FILE_TYPE_CHARDEVICE;
    if (S_ISBLK(mode))
        return FILE_TYPE_BLOCKDEVICE;
    if (S_ISFIFO(mode))
        return FILE_TYPE_FIFO;
    if (S_ISLNK(mode))
        return FILE_TYPE_SYMLINK;
    if (S_ISSOCK(mode))
        return FILE_TYPE_SOCKET;
    return FILE_TYPE_UNKNOWN;
}

static t_permissions get_file_permissions(const mode_t mode)
{
    return ((mode & S_IRUSR) != 0) * PERM_OWNER_READ
        | ((mode & S_IWUSR) != 0) * PERM_OWNER_WRITE
        | ((mode & S_IXUSR) != 0) * PERM_OWNER_EXECUTE
        | ((mode & S_IRGRP) != 0) * PERM_GROUP_READ
        | ((mode & S_IWGRP) != 0) * PERM_GROUP_WRITE
        | ((mode & S_IXGRP) != 0) * PERM_GROUP_EXECUTE
        | ((mode & S_IROTH) != 0) * PERM_OTHER_READ
        | ((mode & S_IWOTH) != 0) * PERM_OTHER_WRITE
        | ((mode & S_IXOTH) != 0) * PERM_OTHER_EXECUTE
        | ((mode & S_ISUID) != 0) * PERM_SETUID
        | ((mode & S_ISGID) != 0) * PERM_SETGID
        | ((mode & S_ISVTX) != 0) * PERM_STICKY;
}

static int is_acl_xattr_unsupported(const int error)
{
    return error == ENOTSUP || error == EOPNOTSUPP;
}

static int is_acl_absent(const int error)
{
    return error == ENODATA || is_acl_xattr_unsupported(error);
}

static t_acl_xattr_status get_acl_xattr_status(const char *path, const char *xattr_name)
{
    if (lgetxattr(path, xattr_name, NULL, 0) >= 0)
        return ACL_XATTR_PRESENT;
    if (is_acl_absent(errno))
        return ACL_XATTR_ABSENT;
    if (errno == EACCES || errno == EPERM || errno == ENOENT)
        return ACL_XATTR_UNKNOWN_CONTINUE;
    return ACL_XATTR_UNKNOWN_STOP;
}

static t_file_acl_type get_file_acl_type(const char *path, const t_file_type type)
{
    const size_t first = type == FILE_TYPE_SYMLINK ? SELINUX : ACCESS_ACL;
    t_file_acl_type fallback = FILE_ACL_NONE;

    for (size_t i = first; i < ACL_ATTRIBUTE_COUNT; i++)
    {
        if (i == DEFAULT_ACL && type != FILE_TYPE_DIRECTORY)
            continue;

        const t_acl_xattr_status status = get_acl_xattr_status(path, attributes[i].name);
        if (status == ACL_XATTR_PRESENT)
            return attributes[i].present;
        if (status == ACL_XATTR_UNKNOWN_STOP)
            return FILE_ACL_UNKNOWN;
        if (status == ACL_XATTR_UNKNOWN_CONTINUE)
            fallback = FILE_ACL_UNKNOWN;
    }

    return fallback;
}

static t_file_metadata create_file_metadata(const struct stat *stats)
{
    t_file_metadata metadata = {
        .blocks = stats->st_blocks,
        .permissions = get_file_permissions(stats->st_mode),
        .type = get_file_type(stats->st_mode),
        .acl_type = FILE_ACL_NONE,
        .link_count = stats->st_nlink,
        .size = stats->st_size,
        .modification_date = {
            .timestamp = stats->st_mtime,
            .nanoseconds = stats->st_mtim.tv_nsec
        },
        .access_date = {
            .timestamp = stats->st_atime,
            .nanoseconds = stats->st_atim.tv_nsec
        }
    };

    if (S_ISCHR(stats->st_mode) || S_ISBLK(stats->st_mode))
    {
        metadata.device = (t_device){
            .major = major(stats->st_rdev),
            .minor = minor(stats->st_rdev)
        };
    }
    return metadata;
}

static int retrieve_target_pointed_by_link(t_file_stats *stats, const char *path)
{
    size_t target_buffer_size = DEFAULT_TARGET_BUFFER_SIZE;
    char *target = ft_safe_calloc(target_buffer_size + 1, sizeof(char));

    while (target_buffer_size <= MAX_SAFE_TARGET_BUFFER_SIZE)
    {
        const ssize_t target_length = readlink(path, target, target_buffer_size);

        if (target_length == -1)
        {
            const int error = errno;
            free(target);
            return error;
        }

        if ((size_t)target_length < target_buffer_size)
        {
            stats->metadata.link_target = target;
            return 0;
        }

        const size_t new_buffer_size = target_buffer_size * TARGET_BUFFER_GROWTH;
        target = ft_safe_realloc(target, target_buffer_size + 1, new_buffer_size + 1);
        target_buffer_size = new_buffer_size;
    }

    free(target);
    return ENAMETOOLONG;
}

static void retrieve_optional_metadata(t_file_stats *stats, const char *path, const struct stat *raw, const t_metadata_level level)
{
    if (level == METADATA_WITH_OWNER)
        stats->metadata.author = identity_get_author(raw->st_uid);
    stats->metadata.group = identity_get_group(raw->st_gid);
    if (stats->metadata.type == FILE_TYPE_SYMLINK)
        stats->target_error = retrieve_target_pointed_by_link(stats, path);
    stats->metadata.acl_type = get_file_acl_type(path, stats->metadata.type);
}

t_file_stats *file_stats_retrieve(const char *path, const t_symlink_policy links, const t_metadata_level level)
{
    struct stat raw;

    if (!ft_is_valid_path(path) || retrieve_basic_metadata(path, links, &raw) == STATS_RETRIEVAL_ERROR)
        return NULL;

    t_file_stats *stats = ft_safe_calloc(1, sizeof(t_file_stats));
    stats->metadata = create_file_metadata(&raw);
    if (level != METADATA_BASIC)
        retrieve_optional_metadata(stats, path, &raw, level);
    return stats;
}

void file_stats_copy_identities(t_file_stats *stats)
{
    if (stats == NULL || stats->owns_identities)
        return;
    if (stats->metadata.author == NULL && stats->metadata.group == NULL)
        return;

    stats->metadata.author = ft_safe_strdup(stats->metadata.author);
    stats->metadata.group = ft_safe_strdup(stats->metadata.group);
    stats->owns_identities = 1;
}

blkcnt_t file_stats_get_blocks(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->metadata.blocks;
}

t_permissions file_stats_get_permissions(const t_file_stats *stats)
{
    if (stats == NULL)
        return PERM_NONE;

    return stats->metadata.permissions;
}

t_file_type file_stats_get_type(const t_file_stats *stats)
{
    if (stats == NULL)
        return FILE_TYPE_UNKNOWN;

    return stats->metadata.type;
}

int file_stats_is_valid(const t_file_stats *stats)
{
    return file_metadata_is_valid(file_stats_get_metadata(stats));
}

t_file_acl_type file_stats_get_acl_type(const t_file_stats *stats)
{
    if (stats == NULL)
        return FILE_ACL_UNKNOWN;

    return stats->metadata.acl_type;
}

nlink_t file_stats_get_link_count(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->metadata.link_count;
}

const char *file_stats_get_author(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->metadata.author;
}

const char *file_stats_get_group(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->metadata.group;
}

off_t file_stats_get_size(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->metadata.size;
}

t_device file_stats_get_device(const t_file_stats *stats)
{
    if (stats == NULL)
        return (t_device){0};

    return stats->metadata.device;
}

t_date file_stats_get_modification_date(const t_file_stats *stats)
{
    if (stats == NULL)
        return date_empty();

    return stats->metadata.modification_date;
}

t_date file_stats_get_access_date(const t_file_stats *stats)
{
    if (stats == NULL)
        return date_empty();

    return stats->metadata.access_date;
}

const char *file_stats_get_link_target(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->metadata.link_target;
}

int file_stats_target_retrieval_failed(const t_file_stats *stats)
{
    return stats != NULL && stats->target_error != 0;
}

void file_stats_report_target_error(const t_file_stats *stats, const char *path)
{
    if (!file_stats_target_retrieval_failed(stats))
        return;

    errno = stats->target_error;
    report_read_symbolic_link_error(path);
}

const t_file_metadata *file_stats_get_metadata(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return &stats->metadata;
}

void file_stats_destroy(t_file_stats **stats)
{
    if (stats == NULL || *stats == NULL)
        return ;

    if ((*stats)->owns_identities)
    {
        free((void *)(*stats)->metadata.author);
        free((void *)(*stats)->metadata.group);
    }
    free((void *)(*stats)->metadata.link_target);
    free(*stats);
    *stats = NULL;
}
