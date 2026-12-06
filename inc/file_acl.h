#pragma once

#include <sys/stat.h>

typedef enum e_file_acl_type
{
    FILE_ACL_NONE,
    FILE_ACL_UNKNOWN,
    FILE_ACL_SELINUX_ONLY,
    FILE_ACL_REAL
} t_file_acl_type;

t_file_acl_type file_acl_retrieve(const char *path, const struct stat *stats);
void file_acl_clear(void);
