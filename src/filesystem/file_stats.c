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
    char *file_name;
    t_file_info info;
    uid_t author_id;
    gid_t group_id;
    int optional_metadata_retrieved;
    char *target;
    int target_retrieval_failed;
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

static int retrieve_file_stats(const char *file_path, struct stat *stats)
{
    int retrieve_error = stat(file_path, stats);

    if (should_retrieve_file_stats_without_following_symlinks(retrieve_error, stats))
        retrieve_error = lstat(file_path, stats);

    return handle_retrieve_error(retrieve_error, file_path);
}

static int retrieve_file_stats_without_following_symlinks(const char *file_path, struct stat *stats)
{
    return handle_retrieve_error(lstat(file_path, stats), file_path);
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

static t_acl_xattr_status get_acl_xattr_status(const t_file_stats *file_stats, const char *xattr_name)
{
    if (lgetxattr(file_stats->file_name, xattr_name, NULL, 0) >= 0)
        return ACL_XATTR_PRESENT;
    if (is_acl_absent(errno))
        return ACL_XATTR_ABSENT;
    if (errno == EACCES || errno == EPERM || errno == ENOENT)
        return ACL_XATTR_UNKNOWN_CONTINUE;
    return ACL_XATTR_UNKNOWN_STOP;
}

static t_file_acl_type get_file_acl_type(const t_file_stats *file_stats)
{
    const size_t first = file_stats->info.type == FILE_TYPE_SYMLINK ? SELINUX : ACCESS_ACL;
    t_file_acl_type fallback = FILE_ACL_NONE;

    for (size_t i = first; i < ACL_ATTRIBUTE_COUNT; i++)
    {
        if (i == DEFAULT_ACL && file_stats->info.type != FILE_TYPE_DIRECTORY)
            continue;

        const t_acl_xattr_status status = get_acl_xattr_status(file_stats, attributes[i].name);
        if (status == ACL_XATTR_PRESENT)
            return attributes[i].present;
        if (status == ACL_XATTR_UNKNOWN_STOP)
            return FILE_ACL_UNKNOWN;
        if (status == ACL_XATTR_UNKNOWN_CONTINUE)
            fallback = FILE_ACL_UNKNOWN;
    }

    return fallback;
}

static t_file_info create_file_info(const struct stat *stats)
{
    t_file_info info = {
        .blocks = stats->st_blocks,
        .permissions = get_file_permissions(stats->st_mode),
        .type = get_file_type(stats->st_mode),
        .acl_type = FILE_ACL_UNKNOWN,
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
        info.device = (t_device){
            .major = major(stats->st_rdev),
            .minor = minor(stats->st_rdev)
        };
    }
    return info;
}

static int retrieve_target_pointed_by_link(t_file_stats *stats)
{
    size_t target_buffer_size = DEFAULT_TARGET_BUFFER_SIZE;
    stats->target = ft_safe_calloc(target_buffer_size + 1, sizeof(char));

    while (target_buffer_size <= MAX_SAFE_TARGET_BUFFER_SIZE)
    {
        const ssize_t target_length = readlink(stats->file_name, stats->target, target_buffer_size);

        if (target_length == -1)
        {
            report_read_symbolic_link_error(stats->file_name);
            free(stats->target);
            stats->target = NULL;
            return -1;
        }

        if ((size_t)target_length < target_buffer_size)
            return 0;

        const size_t new_buffer_size = target_buffer_size * TARGET_BUFFER_GROWTH;
        stats->target = ft_safe_realloc(stats->target, target_buffer_size + 1, new_buffer_size + 1);
        target_buffer_size = new_buffer_size;
    }

    free(stats->target);
    stats->target = NULL;
    return -1;
}

static t_file_stats *from_stat(const char *path, const struct stat *raw)
{
    t_file_stats *stats = ft_safe_calloc(1, sizeof(t_file_stats));

    *stats = (t_file_stats){
        .file_name = ft_safe_strdup(path),
        .info = create_file_info(raw),
        .author_id = raw->st_uid,
        .group_id = raw->st_gid
    };

    return stats;
}

static int file_info_is_valid(const t_file_info *info)
{
    return info != NULL && info->type != FILE_TYPE_UNKNOWN;
}

t_file_stats *file_stats_get(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (retrieve_file_stats(file_path, &stats) == STATS_RETRIEVAL_ERROR)
        return NULL;

    return from_stat(file_path, &stats);
}

t_file_stats *file_stats_get_following_symlinks(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (stat(file_path, &stats) == -1)
        return NULL;

    return from_stat(file_path, &stats);
}

t_file_stats *file_stats_get_without_following_symlinks(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (retrieve_file_stats_without_following_symlinks(file_path, &stats) == STATS_RETRIEVAL_ERROR)
        return NULL;

    return from_stat(file_path, &stats);
}

blkcnt_t file_stats_get_blocks(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->info.blocks;
}

t_permissions file_stats_get_permissions(const t_file_stats *stats)
{
    if (stats == NULL)
        return PERM_NONE;

    return stats->info.permissions;
}

t_file_type file_stats_get_type(const t_file_stats *stats)
{
    if (stats == NULL)
        return FILE_TYPE_UNKNOWN;

    return stats->info.type;
}

int file_stats_is_valid(const t_file_stats *stats)
{
    return file_info_is_valid(file_stats_get_info(stats));
}

t_metadata_status file_stats_retrieve_optional_metadata(t_file_stats *stats, const int include_owner)
{
    if (stats == NULL)
        return METADATA_FAILED;

    if (include_owner && stats->info.author == NULL)
        stats->info.author = identity_get_author(stats->author_id);
    if (!stats->optional_metadata_retrieved)
    {
        stats->info.group = identity_get_group(stats->group_id);
        if (stats->info.type == FILE_TYPE_SYMLINK)
            stats->target_retrieval_failed = retrieve_target_pointed_by_link(stats) == -1;
        stats->info.acl_type = get_file_acl_type(stats);
        stats->optional_metadata_retrieved = 1;
    }
    if (stats->target_retrieval_failed)
        return METADATA_FAILED;
    return METADATA_READY;
}

t_file_acl_type file_stats_get_acl_type(const t_file_stats *stats)
{
    if (stats == NULL)
        return FILE_ACL_UNKNOWN;

    return stats->info.acl_type;
}

nlink_t file_stats_get_link_count(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->info.link_count;
}

const char *file_stats_get_author(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->info.author;
}

const char *file_stats_get_group(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->info.group;
}

off_t file_stats_get_size(const t_file_stats *stats)
{
    if (stats == NULL)
        return 0;

    return stats->info.size;
}

t_device file_stats_get_device(const t_file_stats *stats)
{
    if (stats == NULL)
        return (t_device){0};

    return stats->info.device;
}

t_date file_stats_get_modification_date(const t_file_stats *stats)
{
    if (stats == NULL)
        return date_empty();

    return stats->info.modification_date;
}

t_date file_stats_get_access_date(const t_file_stats *stats)
{
    if (stats == NULL)
        return date_empty();

    return stats->info.access_date;
}

const char *file_stats_get_link_target(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return stats->target;
}

int file_stats_target_retrieval_failed(const t_file_stats *stats)
{
    return stats != NULL && stats->target_retrieval_failed;
}

const t_file_info *file_stats_get_info(const t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return &stats->info;
}

void file_stats_destroy(t_file_stats **stats)
{
    if (stats == NULL || *stats == NULL)
        return ;

    free((*stats)->file_name);
    free((*stats)->target);
    free(*stats);
    *stats = NULL;
}
