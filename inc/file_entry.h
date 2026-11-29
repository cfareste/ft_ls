#pragma once

#include "file_stats.h"

typedef struct s_parsed_arguments t_parsed_arguments;
typedef struct s_file_entry t_file_entry;
typedef struct s_file_entry_array t_file_entry_array;

t_file_entry *file_entry_create(const char *file_name);
t_file_entry *file_entry_create_from_stats(const char *file_name, t_file_stats *file_stats);
void file_entry_set_metadata_from_stats(t_file_entry *entry, const t_file_stats *file_stats);
void file_entry_set_advanced_metadata_from_stats(t_file_entry *entry, t_file_stats *file_stats, int retrieve_author);
t_file_entry_array *file_entry_array_create(void);
const char *file_entry_get_name(const t_file_entry *file_entry);
size_t file_entry_get_name_length(const t_file_entry *file_entry);
void file_entry_set_name(t_file_entry *entry, const char *name);
const char *file_entry_get_path(const t_file_entry *file_entry);
void file_entry_set_path(t_file_entry *entry, const char *path);
/* Takes ownership of the allocated path. */
void file_entry_take_path(t_file_entry *entry, char *path);
long file_entry_get_blocks(const t_file_entry *entry);
void file_entry_set_blocks(t_file_entry *entry, long blocks);
t_permissions file_entry_get_permissions(const t_file_entry *entry);
void file_entry_set_permissions(t_file_entry *entry, t_permissions permissions);
t_file_type file_entry_get_file_type(const t_file_entry *entry);
void file_entry_set_file_type(t_file_entry *entry, t_file_type file_type);
t_file_acl_type file_entry_get_acl_type(const t_file_entry *entry);
void file_entry_set_acl_type(t_file_entry *entry, t_file_acl_type acl_type);
unsigned long file_entry_get_link_count(const t_file_entry *entry);
void file_entry_set_link_count(t_file_entry *entry, unsigned long link_count);
const char *file_entry_get_author(const t_file_entry *entry);
void file_entry_set_author(t_file_entry *entry, const char *author);
const char *file_entry_get_group(const t_file_entry *entry);
void file_entry_set_group(t_file_entry *entry, const char *group);
long file_entry_get_size(const t_file_entry *entry);
void file_entry_set_size(t_file_entry *entry, long size);
t_device file_entry_get_device(const t_file_entry *entry);
void file_entry_set_device(t_file_entry *entry, t_device device);
t_date file_entry_get_modification_date(const t_file_entry *entry);
t_date file_entry_get_access_date(const t_file_entry *entry);
void file_entry_set_modification_date(t_file_entry *entry, t_date modification_date);
const char *file_entry_get_link_target(const t_file_entry *entry);
void file_entry_set_link_target(t_file_entry *entry, const char *target);
const t_file_entry *file_entry_array_get_at(const t_file_entry_array *file_entry_array, unsigned int index);
void file_entry_array_push(t_file_entry_array *array, t_file_entry *entry);
void file_entry_array_update_widths_from_stats(t_file_entry_array *array, t_file_stats *stats, int retrieve_author);
unsigned int file_entry_array_get_length(const t_file_entry_array *file_entry_array);
int file_entry_array_has_acl(const t_file_entry_array *file_entry_array);
long file_entry_array_get_total_blocks(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_link_count(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_author_width(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_group_width(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_size(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_device_width(const t_file_entry_array *file_entry_array);
size_t file_entry_array_get_biggest_date_width(const t_file_entry_array *file_entry_array);
void file_entry_array_sort(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array);
void file_entry_destroy(t_file_entry **file_entry);
void file_entry_array_destroy(t_file_entry_array **file_entry_array);
