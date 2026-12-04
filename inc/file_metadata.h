#pragma once

#include "date.h"
#include "device.h"

typedef enum e_file_type
{
    FILE_TYPE_NONE,
    FILE_TYPE_UNKNOWN,
    FILE_TYPE_REGULAR,
    FILE_TYPE_DIRECTORY,
    FILE_TYPE_CHARDEVICE,
    FILE_TYPE_BLOCKDEVICE,
    FILE_TYPE_FIFO,
    FILE_TYPE_SYMLINK,
    FILE_TYPE_SOCKET
} t_file_type;

typedef enum e_file_acl_type
{
    FILE_ACL_NONE,
    FILE_ACL_UNKNOWN,
    FILE_ACL_SELINUX_ONLY,
    FILE_ACL_REAL
} t_file_acl_type;

typedef enum e_permissions
{
    PERM_NONE = 0,
    PERM_OWNER_READ = 1 << 0,
    PERM_OWNER_WRITE = 1 << 1,
    PERM_OWNER_EXECUTE = 1 << 2,
    PERM_GROUP_READ = 1 << 3,
    PERM_GROUP_WRITE = 1 << 4,
    PERM_GROUP_EXECUTE = 1 << 5,
    PERM_OTHER_READ = 1 << 6,
    PERM_OTHER_WRITE = 1 << 7,
    PERM_OTHER_EXECUTE = 1 << 8,
    PERM_SETUID = 1 << 9,
    PERM_SETGID = 1 << 10,
    PERM_STICKY = 1 << 11
} t_permissions;

typedef struct s_file_metadata
{
    t_file_type type;
    t_permissions permissions;
    t_date modification_date;
    t_date access_date;
    t_file_acl_type acl_type;
    t_device device;
    unsigned long link_count;
    long size;
    long blocks;
    const char *author;
    const char *group;
    const char *link_target;
} t_file_metadata;

int file_metadata_is_valid(const t_file_metadata *metadata);
