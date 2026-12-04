#pragma once

#include "file_info.h"

typedef struct s_file_stats t_file_stats;

typedef enum e_metadata_status
{
    METADATA_READY,
    METADATA_FAILED
} t_metadata_status;

t_metadata_status file_stats_retrieve_optional_metadata(t_file_stats *stats, int include_owner);
t_file_stats *file_stats_get(const char *file_path);
t_file_stats *file_stats_get_following_symlinks(const char *file_path);
t_file_stats *file_stats_get_without_following_symlinks(const char *file_path);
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
void file_stats_destroy(t_file_stats **stats);
const t_file_info *file_stats_get_info(const t_file_stats *stats);
