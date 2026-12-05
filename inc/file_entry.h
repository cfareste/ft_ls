#pragma once

#include <stddef.h>
#include "sorter.h"
#include "file_metadata.h"

typedef struct s_file_entry t_file_entry;

t_file_entry *file_entry_create(const char *name, const char *lookup_path, const t_file_metadata *metadata);
const t_file_metadata *file_entry_get_metadata(const t_file_entry *entry);
const char *file_entry_get_name(const t_file_entry *entry);
size_t file_entry_get_name_length(const t_file_entry *entry);
const char *file_entry_get_path(const t_file_entry *entry);
long file_entry_get_blocks(const t_file_entry *entry);
t_permissions file_entry_get_permissions(const t_file_entry *entry);
int file_entry_is_valid(const t_file_entry *entry);
t_file_type file_entry_get_type(const t_file_entry *entry);
void file_entry_set_type(t_file_entry *entry, t_file_type file_type);
t_file_acl_type file_entry_get_acl_type(const t_file_entry *entry);
unsigned long file_entry_get_link_count(const t_file_entry *entry);
const char *file_entry_get_author(const t_file_entry *entry);
const char *file_entry_get_group(const t_file_entry *entry);
long file_entry_get_size(const t_file_entry *entry);
t_device file_entry_get_device(const t_file_entry *entry);
t_date file_entry_get_modification_date(const t_file_entry *entry);
t_date file_entry_get_access_date(const t_file_entry *entry);
const char *file_entry_get_link_target(const t_file_entry *entry);
void file_entry_set_link_target(t_file_entry *entry, const char *target);
void file_entry_destroy(t_file_entry **file_entry);
t_comparator_fn file_entry_get_comparator(t_sort_policy policy);
int file_entry_can_be_recursed(const t_file_entry *entry);
