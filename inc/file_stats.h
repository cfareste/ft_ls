#pragma once

#include "file_metadata.h"

typedef struct s_file_stats t_file_stats;

typedef enum e_metadata_level
{
    METADATA_BASIC,
    METADATA_WITHOUT_OWNER,
    METADATA_WITH_OWNER
} t_metadata_level;

typedef enum e_symlink_policy
{
    KEEP_SYMLINK,
    FOLLOW_DIRECTORY_SYMLINK,
    FOLLOW_TARGET_SILENTLY
} t_symlink_policy;

t_file_stats *file_stats_retrieve(const char *path, t_symlink_policy links, t_metadata_level level);
void file_stats_copy_identities(t_file_stats *stats);
long file_stats_get_blocks(const t_file_stats *stats);
t_permissions file_stats_get_permissions(const t_file_stats *stats);
int file_stats_is_valid(const t_file_stats *stats);
t_file_type file_stats_get_type(const t_file_stats *stats);
t_file_acl_type file_stats_get_acl_type(const t_file_stats *stats);
unsigned long file_stats_get_link_count(const t_file_stats *stats);
const char *file_stats_get_author(const t_file_stats *stats);
const char *file_stats_get_group(const t_file_stats *stats);
long file_stats_get_size(const t_file_stats *stats);
t_device file_stats_get_device(const t_file_stats *stats);
t_date file_stats_get_modification_date(const t_file_stats *stats);
t_date file_stats_get_access_date(const t_file_stats *stats);
const char *file_stats_get_link_target(const t_file_stats *stats);
int file_stats_target_retrieval_failed(const t_file_stats *stats);
void file_stats_report_target_error(const t_file_stats *stats, const char *path);
void file_stats_destroy(t_file_stats **stats);
const t_file_metadata *file_stats_get_metadata(const t_file_stats *stats);
