#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/xattr.h>
#include "file_acl.h"

typedef enum e_acl_xattr_status
{
    ACL_XATTR_PRESENT,
    ACL_XATTR_ABSENT,
    ACL_XATTR_UNSUPPORTED,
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
    [ACCESS_ACL] = { "system.posix_acl_access", FILE_ACL_REAL },
    [DEFAULT_ACL] = { "system.posix_acl_default", FILE_ACL_REAL },
    [SELINUX] = { "security.selinux", FILE_ACL_SELINUX_ONLY }
};

static struct
{
    dev_t device;
    bool valid;
} unsupported_device;

static t_acl_xattr_status get_acl_xattr_status(const char *path, const char *xattr_name)
{
    if (lgetxattr(path, xattr_name, NULL, 0) >= 0)
        return ACL_XATTR_PRESENT;
    if (errno == ENOTSUP || errno == EOPNOTSUPP)
        return ACL_XATTR_UNSUPPORTED;
    if (errno == ENODATA)
        return ACL_XATTR_ABSENT;
    if (errno == EACCES || errno == EPERM || errno == ENOENT)
        return ACL_XATTR_UNKNOWN_CONTINUE;
    return ACL_XATTR_UNKNOWN_STOP;
}

t_file_acl_type file_acl_retrieve(const char *path, const struct stat *stats)
{
    if (unsupported_device.valid && unsupported_device.device == stats->st_dev)
        return FILE_ACL_NONE;

    const bool is_symlink = S_ISLNK(stats->st_mode);
    const size_t first = is_symlink ? SELINUX : ACCESS_ACL;
    t_file_acl_type fallback = FILE_ACL_NONE;
    bool all_unsupported = true;

    for (size_t i = first; i < ACL_ATTRIBUTE_COUNT; i++)
    {
        if (i == DEFAULT_ACL && !S_ISDIR(stats->st_mode))
            continue;

        const t_acl_xattr_status status = get_acl_xattr_status(path, attributes[i].name);
        if (status == ACL_XATTR_PRESENT)
            return attributes[i].present;
        if (status == ACL_XATTR_UNKNOWN_STOP)
            return FILE_ACL_UNKNOWN;
        if (status == ACL_XATTR_UNKNOWN_CONTINUE)
            fallback = FILE_ACL_UNKNOWN;
        if (status != ACL_XATTR_UNSUPPORTED)
            all_unsupported = false;
    }

    if (all_unsupported && !is_symlink)
    {
        unsupported_device.device = stats->st_dev;
        unsupported_device.valid = true;
    }
    return fallback;
}

void file_acl_clear(void)
{
    unsupported_device.valid = false;
}
