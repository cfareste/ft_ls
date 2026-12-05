#pragma once

#include <stddef.h>
#include "file_entry.h"
#include "file_stats.h"

typedef struct s_file_entry_array t_file_entry_array;

typedef struct s_listing_widths
{
    size_t links;
    size_t author;
    size_t group;
    size_t size;
    size_t device;
    size_t date;
} t_listing_widths;

t_file_entry_array *file_entry_array_create(void);
const t_file_entry *file_entry_array_get_at(const t_file_entry_array *file_entry_array, unsigned int index);
void file_entry_array_push(t_file_entry_array *array, t_file_entry *entry);
void file_entry_array_update_widths_from_stats(t_file_entry_array *array, const t_file_stats *stats);
unsigned int file_entry_array_get_length(const t_file_entry_array *file_entry_array);
int file_entry_array_has_acl(const t_file_entry_array *file_entry_array);
long file_entry_array_get_total_blocks(const t_file_entry_array *file_entry_array);
void file_entry_array_sort(const t_file_entry_array *file_entry_array, t_sort_policy policy);
void file_entry_array_destroy(t_file_entry_array **file_entry_array);
t_listing_widths file_entry_array_get_widths(const t_file_entry_array *array);
