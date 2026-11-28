#include <grp.h>
#include <pwd.h>
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <sys/xattr.h>
#include <unistd.h>
#include "libft.h"
#include "file_stats.h"
#include "error_reporter.h"

#define STATS_RETRIEVAL_ERROR (-1)
#define STATS_RETRIEVAL_SUCCESS 0
#define DEFAULT_TARGET_BUFFER_SIZE 128
#define MAX_SAFE_TARGET_BUFFER_SIZE ((SIZE_MAX - 1) / 2)
#define IDENTITY_BUCKET_COUNT 256

struct s_file_stats
{
    char *file_name;
    blkcnt_t blocks;
    t_permissions permissions;
    t_file_type type;
    t_file_acl_type acl_type;
    int acl_type_retrieval_attempted;
    int acl_retrieval_failed;
    nlink_t link_count;
    uid_t author_id;
    gid_t group_id;
    off_t size;
    t_device device;
    t_date modification_date;
    t_date access_date;
    char *target;
    int target_retrieval_attempted;
    int target_retrieval_failed;
};

typedef struct s_cached_identity
{
    uintmax_t id;
    char *name;
    struct s_cached_identity *next;
} t_cached_identity;

static t_cached_identity *author_cache[IDENTITY_BUCKET_COUNT];
static t_cached_identity *group_cache[IDENTITY_BUCKET_COUNT];

typedef enum e_acl_xattr_status
{
    ACL_XATTR_PRESENT,
    ACL_XATTR_ABSENT,
    ACL_XATTR_UNKNOWN,
    ACL_XATTR_ERROR
} t_acl_xattr_status;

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
    t_permissions permissions = PERM_NONE;

    if (mode & S_IRUSR)
        permissions |= PERM_OWNER_READ;
    if (mode & S_IWUSR)
        permissions |= PERM_OWNER_WRITE;
    if (mode & S_IXUSR)
        permissions |= PERM_OWNER_EXECUTE;
    if (mode & S_IRGRP)
        permissions |= PERM_GROUP_READ;
    if (mode & S_IWGRP)
        permissions |= PERM_GROUP_WRITE;
    if (mode & S_IXGRP)
        permissions |= PERM_GROUP_EXECUTE;
    if (mode & S_IROTH)
        permissions |= PERM_OTHER_READ;
    if (mode & S_IWOTH)
        permissions |= PERM_OTHER_WRITE;
    if (mode & S_IXOTH)
        permissions |= PERM_OTHER_EXECUTE;
    if (mode & S_ISUID)
        permissions |= PERM_SETUID;
    if (mode & S_ISGID)
        permissions |= PERM_SETGID;
    if (mode & S_ISVTX)
        permissions |= PERM_STICKY;
    return permissions;
}

static int is_acl_xattr_unsupported(const int error)
{
    return error == ENOTSUP || error == EOPNOTSUPP;
}

static int is_acl_absent(const int error)
{
    return error == ENODATA || is_acl_xattr_unsupported(error);
}

static int is_acl_error_permission_denied(const int error)
{
    return error == EACCES || error == EPERM || error == ENOENT;
}

static t_acl_xattr_status get_acl_xattr_status(t_file_stats *file_stats, const char *xattr_name)
{
    if (lgetxattr(file_stats->file_name, xattr_name, NULL, 0) >= 0)
        return ACL_XATTR_PRESENT;

    const int error = errno;
    if (is_acl_error_permission_denied(error))
        return ACL_XATTR_UNKNOWN;
    if (is_acl_absent(error))
        return ACL_XATTR_ABSENT;

    errno = error;
    report_acl_error(file_stats->file_name);
    file_stats->acl_retrieval_failed = 1;
    return ACL_XATTR_ERROR;
}

static t_file_acl_type get_file_acl_type(t_file_stats *file_stats)
{
    int has_unknown_acl = 0;

    if (file_stats->type != FILE_TYPE_SYMLINK)
    {
        const t_acl_xattr_status access_acl_status =
            get_acl_xattr_status(file_stats, "system.posix_acl_access");

        if (access_acl_status == ACL_XATTR_PRESENT)
            return FILE_ACL_REAL;
        if (access_acl_status == ACL_XATTR_ERROR)
            return FILE_ACL_NONE;
        has_unknown_acl = access_acl_status == ACL_XATTR_UNKNOWN;

        if (file_stats->type == FILE_TYPE_DIRECTORY)
        {
            const t_acl_xattr_status default_acl_status =
                get_acl_xattr_status(file_stats, "system.posix_acl_default");

            if (default_acl_status == ACL_XATTR_PRESENT)
                return FILE_ACL_REAL;
            if (default_acl_status == ACL_XATTR_ERROR)
                return FILE_ACL_NONE;
            has_unknown_acl |= default_acl_status == ACL_XATTR_UNKNOWN;
        }
    }

    const t_acl_xattr_status selinux_status =
        get_acl_xattr_status(file_stats, "security.selinux");
    if (selinux_status == ACL_XATTR_PRESENT)
        return FILE_ACL_SELINUX_ONLY;
    if (selinux_status == ACL_XATTR_ERROR)
        return FILE_ACL_NONE;
    has_unknown_acl |= selinux_status == ACL_XATTR_UNKNOWN;

    if (has_unknown_acl)
        return FILE_ACL_UNKNOWN;

    return FILE_ACL_NONE;
}

static void initialize_stats(t_file_stats *file_stats, const char *file_path, const struct stat *stats)
{
    file_stats->file_name = ft_safe_strdup(file_path);
    file_stats->blocks = stats->st_blocks;
    file_stats->permissions = get_file_permissions(stats->st_mode);
    file_stats->type = get_file_type(stats->st_mode);
    file_stats->acl_type = FILE_ACL_UNKNOWN;
    file_stats->link_count = stats->st_nlink;
    file_stats->author_id = stats->st_uid;
    file_stats->group_id = stats->st_gid;
    file_stats->size = stats->st_size;
    if (S_ISCHR(stats->st_mode) || S_ISBLK(stats->st_mode))
    {
        file_stats->device.major = major(stats->st_rdev);
        file_stats->device.minor = minor(stats->st_rdev);
    }
    file_stats->modification_date.timestamp = stats->st_mtime;
    file_stats->modification_date.nanoseconds = stats->st_mtim.tv_nsec;
    file_stats->access_date.timestamp = stats->st_atime;
    file_stats->access_date.nanoseconds = stats->st_atim.tv_nsec;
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

        const size_t new_buffer_size = target_buffer_size * 2;
        stats->target = ft_safe_realloc(stats->target, target_buffer_size + 1, new_buffer_size + 1);
        target_buffer_size = new_buffer_size;
    }

    free(stats->target);
    stats->target = NULL;
    return -1;
}

t_file_stats *file_stats_get(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (retrieve_file_stats(file_path, &stats) == STATS_RETRIEVAL_ERROR)
        return NULL;

    t_file_stats *file_stats = ft_safe_calloc(1, sizeof(t_file_stats));
    initialize_stats(file_stats, file_path, &stats);
    return file_stats;
}

t_file_stats *file_stats_get_following_symlinks(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (stat(file_path, &stats) == -1)
        return NULL;

    t_file_stats *file_stats = ft_safe_calloc(1, sizeof(t_file_stats));
    initialize_stats(file_stats, file_path, &stats);
    return file_stats;
}

t_file_stats *file_stats_get_without_following_symlinks(const char *file_path)
{
    if (!ft_is_valid_path(file_path))
        return NULL;

    struct stat stats;
    if (retrieve_file_stats_without_following_symlinks(file_path, &stats) == STATS_RETRIEVAL_ERROR)
        return NULL;

    t_file_stats *file_stats = ft_safe_calloc(1, sizeof(t_file_stats));
    initialize_stats(file_stats, file_path, &stats);
    return file_stats;
}

blkcnt_t file_stats_get_blocks(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return 0;

    return file_stats->blocks;
}

t_permissions file_stats_get_permissions(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return PERM_NONE;

    return file_stats->permissions;
}

t_file_type file_stats_get_file_type(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return FILE_TYPE_UNKNOWN;

    return file_stats->type;
}

t_file_acl_type file_stats_get_acl_type(t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return FILE_ACL_UNKNOWN;

    if (!file_stats->acl_type_retrieval_attempted)
    {
        file_stats->acl_type = get_file_acl_type(file_stats);
        file_stats->acl_type_retrieval_attempted = 1;
    }

    return file_stats->acl_type;
}

int file_stats_acl_retrieval_failed(const t_file_stats *file_stats)
{
    return file_stats != NULL && file_stats->acl_retrieval_failed;
}

nlink_t file_stats_get_link_count(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return 0;

    return file_stats->link_count;
}

static const char *lookup_author_name(const uintmax_t id)
{
    const struct passwd *author = getpwuid((uid_t)id);
    return author == NULL ? NULL : author->pw_name;
}

static const char *lookup_group_name(const uintmax_t id)
{
    const struct group *group = getgrgid((gid_t)id);
    return group == NULL ? NULL : group->gr_name;
}

static const char *get_cached_identity(t_cached_identity **cache, const uintmax_t id,
    const char *(*lookup_name)(uintmax_t))
{
    t_cached_identity **bucket = &cache[id % IDENTITY_BUCKET_COUNT];

    for (const t_cached_identity *entry = *bucket; entry != NULL; entry = entry->next)
    {
        if (entry->id == id)
            return entry->name;
    }

    t_cached_identity *entry = ft_safe_calloc(1, sizeof(*entry));
    const char *name = lookup_name(id);
    entry->id = id;
    entry->name = name == NULL ? ft_safe_itoa((int)id) : ft_safe_strdup(name);
    entry->next = *bucket;
    *bucket = entry;
    return entry->name;
}

static void clear_identity_cache(t_cached_identity **cache)
{
    for (size_t i = 0; i < IDENTITY_BUCKET_COUNT; i++)
    {
        while (cache[i] != NULL)
        {
            t_cached_identity *entry = cache[i];
            cache[i] = entry->next;
            free(entry->name);
            free(entry);
        }
    }
}

void file_stats_clear_identity_cache(void)
{
    clear_identity_cache(author_cache);
    clear_identity_cache(group_cache);
}

const char *file_stats_get_author(t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return get_cached_identity(author_cache, stats->author_id, lookup_author_name);
}

const char *file_stats_get_group(t_file_stats *stats)
{
    if (stats == NULL)
        return NULL;

    return get_cached_identity(group_cache, stats->group_id, lookup_group_name);
}

off_t file_stats_get_size(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return 0;

    return file_stats->size;
}

t_device file_stats_get_device(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return (t_device){0};

    return file_stats->device;
}

t_date file_stats_get_modification_date(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return (t_date){0};

    return file_stats->modification_date;
}

t_date file_stats_get_access_date(const t_file_stats *file_stats)
{
    if (file_stats == NULL)
        return (t_date){0};

    return file_stats->access_date;
}

const char *file_stats_get_target_pointed_by_link(t_file_stats *stats)
{
    if (stats == NULL || stats->type != FILE_TYPE_SYMLINK)
        return NULL;

    if (!stats->target_retrieval_attempted)
    {
        stats->target_retrieval_attempted = 1;
        stats->target_retrieval_failed = retrieve_target_pointed_by_link(stats) == -1;
    }

    return stats->target;
}

int file_stats_target_retrieval_failed(const t_file_stats *stats)
{
    return stats != NULL && stats->target_retrieval_failed;
}

void file_stats_destroy(t_file_stats **file_stats)
{
    if (file_stats == NULL || *file_stats == NULL)
        return ;

    free((*file_stats)->file_name);
    free((*file_stats)->target);
    free(*file_stats);
    *file_stats = NULL;
}
