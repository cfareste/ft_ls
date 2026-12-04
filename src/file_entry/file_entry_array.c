#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include "file_entry_array.h"
#include "libft.h"

#define DEFAULT_CAPACITY 8
#define GROWTH_MULTIPLIER 2
#define DATE_COLUMN_WIDTH 12

struct s_file_entry_array
{
    void **entries;
    unsigned int count;
    unsigned int max_capacity;
    long total_blocks;
    unsigned long biggest_link_count;
    size_t biggest_author_width;
    size_t biggest_group_width;
    long biggest_size;
    size_t biggest_device_width;
    size_t biggest_date_width;
    int has_acl;
};

static void increase_entries_capacity(t_file_entry_array *array)
{
    const size_t capacity = array->max_capacity;

    if (capacity > UINT_MAX / GROWTH_MULTIPLIER || capacity > SIZE_MAX / sizeof(void *) / GROWTH_MULTIPLIER)
        exit(ENOMEM);

    const size_t old_bytes = capacity * sizeof(void *);
    array->entries = ft_safe_realloc(array->entries, old_bytes, old_bytes * GROWTH_MULTIPLIER);
    array->max_capacity *= GROWTH_MULTIPLIER;
}

static size_t get_text_width(const char *text)
{
    if (text == NULL)
        return 0;

    return ft_strlen(text);
}

static int file_info_is_valid(const t_file_info *info)
{
    return info != NULL && info->type != FILE_TYPE_UNKNOWN;
}

static void update_array_metadata(t_file_entry_array *array, const t_file_info *entry, const int show_author)
{
    if (entry->acl_type != FILE_ACL_NONE)
        array->has_acl = 1;

    array->biggest_link_count = ft_max(array->biggest_link_count, entry->link_count);

    if (show_author)
        array->biggest_author_width = ft_max(array->biggest_author_width, get_text_width(entry->author));

    array->biggest_group_width = ft_max(array->biggest_group_width, get_text_width(entry->group));

    if (entry->size > array->biggest_size)
        array->biggest_size = entry->size;

    if (entry->type == FILE_TYPE_CHARDEVICE || entry->type == FILE_TYPE_BLOCKDEVICE)
    {
        const size_t device_width = ft_count_digits(entry->device.major) + ft_count_digits(entry->device.minor);
        array->biggest_device_width = ft_max(array->biggest_device_width, device_width);
    }

    if (file_info_is_valid(entry))
        array->biggest_date_width = DATE_COLUMN_WIDTH;
}

t_file_entry_array *file_entry_array_create(void)
{
    t_file_entry_array *array = ft_safe_calloc(1, sizeof(t_file_entry_array));

    array->entries = ft_safe_calloc(DEFAULT_CAPACITY, sizeof(void *));
    array->total_blocks = 0;
    array->count = 0;
    array->biggest_date_width = 1;
    array->max_capacity = DEFAULT_CAPACITY;

    return array;
}

const t_file_entry *file_entry_array_get_at(const t_file_entry_array *file_entry_array, const unsigned int index)
{
    if (file_entry_array == NULL || index >= file_entry_array->count)
        return NULL;

    return file_entry_array->entries[index];
}

void file_entry_array_push(t_file_entry_array *array, t_file_entry *entry)
{
    if (array == NULL || entry == NULL)
        return;

    const t_file_info *measurement = file_entry_get_info(entry);

    if (array->count >= array->max_capacity)
        increase_entries_capacity(array);
    array->entries[array->count] = entry;
    array->count++;
    array->total_blocks += measurement->blocks;
    update_array_metadata(array, measurement, 1);
}

void file_entry_array_update_widths_from_stats(t_file_entry_array *array, const t_file_stats *stats, const int retrieve_author)
{
    if (array == NULL || array->count == 0 || stats == NULL)
        return;

    update_array_metadata(array, file_stats_get_info(stats), retrieve_author);
}

unsigned int file_entry_array_get_length(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->count;
}

int file_entry_array_has_acl(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->has_acl;
}

long file_entry_array_get_total_blocks(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->total_blocks;
}

t_listing_widths file_entry_array_get_widths(const t_file_entry_array *array)
{
    if (array == NULL)
        return (t_listing_widths){0};

    return (t_listing_widths){
        .links = array->count ? ft_count_digits(array->biggest_link_count) : 0,
        .author = array->biggest_author_width,
        .group = array->biggest_group_width,
        .size = array->count ? ft_count_digits((unsigned long)array->biggest_size) : 0,
        .device = array->biggest_device_width,
        .date = array->biggest_date_width
    };
}

void file_entry_array_sort(const t_file_entry_array *file_entry_array, const t_sort_policy policy)
{
    if (file_entry_array == NULL)
        return ;

    sort_pointer_array(file_entry_array->entries, file_entry_array->count, policy, file_entry_get_comparator(policy));
}

void file_entry_array_destroy(t_file_entry_array **file_entry_array)
{
    if (file_entry_array == NULL || *file_entry_array == NULL)
        return;

    for (unsigned int i = 0; i < (*file_entry_array)->count; i++)
    {
        t_file_entry *entry = (*file_entry_array)->entries[i];
        file_entry_destroy(&entry);
    }
    free((*file_entry_array)->entries);
    free(*file_entry_array);
    *file_entry_array = NULL;
}
