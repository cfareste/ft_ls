#include <stdlib.h>
#include "file_entry.h"
#include "sorter.h"
#include "parsed_arguments.h"
#include "libft.h"

#define DEFAULT_CAPACITY 8

struct s_file_entry
{
    char *name;
    size_t name_length;
    char *path;
    long blocks;
    t_permissions permissions;
    t_file_type type;
    t_file_acl_type acl_type;
    unsigned long link_count;
    const char *author;
    const char *group;
    int owns_author;
    int owns_group;
    long size;
    t_device device;
    t_date modification_date;
    t_date access_date;
    char *target;
};

struct s_file_entry_array
{
    t_file_entry **entries;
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

static size_t count_unsigned_digits(unsigned long number)
{
    size_t digit_count = 1;

    while (number >= 10)
    {
        number /= 10;
        digit_count++;
    }
    return digit_count;
}

static int compare_by_entry_name(const void *first_entry, const void *second_entry)
{
    const char *first_entry_name = file_entry_get_name(first_entry);
    const char *second_entry_name = file_entry_get_name(second_entry);

    return ft_strcmp(first_entry_name, second_entry_name);
}

static int compare_by_entry_modification_time(const void *first_item, const void *second_item)
{
    const t_file_entry *first = first_item;
    const t_file_entry *second = second_item;
    const int comparison = date_compare_newest_first(file_entry_get_modification_date(first), file_entry_get_modification_date(second));

    return comparison == 0 ? compare_by_entry_name(first, second) : comparison;
}

static int compare_by_entry_access_time(const void *first_item, const void *second_item)
{
    const t_file_entry *first = first_item;
    const t_file_entry *second = second_item;
    const int comparison = date_compare_newest_first(file_entry_get_access_date(first), file_entry_get_access_date(second));

    return comparison == 0 ? compare_by_entry_name(first, second) : comparison;
}

static void increase_entries_capacity(t_file_entry_array *array)
{
    const unsigned int old_capacity = array->max_capacity;
    const unsigned int new_capacity = array->max_capacity * 2;

    array->max_capacity = new_capacity;
    array->entries = ft_safe_realloc(array->entries,
                                    (old_capacity + 1) * sizeof(t_file_entry *),
                                    (new_capacity + 1) * sizeof(t_file_entry *));
}

t_file_entry *file_entry_create(const char *file_name)
{
    if (!ft_is_valid_path(file_name))
        return NULL;

    t_file_entry *file_entry = ft_safe_calloc(1, sizeof(t_file_entry));
    file_entry_set_name(file_entry, file_name);
    file_entry->blocks = 0;
    file_entry->permissions = PERM_NONE;
    file_entry->type = FILE_TYPE_UNKNOWN;
    file_entry->link_count = 0;

    return file_entry;
}

t_file_entry *file_entry_create_from_stats(const char *file_name, t_file_stats *file_stats)
{
    t_file_entry *file_entry = file_entry_create(file_name);

    file_entry_set_metadata_from_stats(file_entry, file_stats);
    return file_entry;
}

void file_entry_set_metadata_from_stats(t_file_entry *file_entry, const t_file_stats *file_stats)
{
    if (file_entry == NULL || file_stats == NULL)
        return;

    file_entry_set_blocks(file_entry, file_stats_get_blocks(file_stats));
    file_entry_set_permissions(file_entry, file_stats_get_permissions(file_stats));
    file_entry_set_file_type(file_entry, file_stats_get_file_type(file_stats));
    file_entry_set_link_count(file_entry, file_stats_get_link_count(file_stats));
    file_entry_set_size(file_entry, file_stats_get_size(file_stats));
    file_entry_set_device(file_entry, file_stats_get_device(file_stats));
    file_entry_set_modification_date(file_entry, file_stats_get_modification_date(file_stats));
    file_entry->access_date = file_stats_get_access_date(file_stats);
}

void file_entry_set_advanced_metadata_from_stats(t_file_entry *entry, t_file_stats *file_stats, const int retrieve_author)
{
    if (entry == NULL || file_stats == NULL)
        return;

    if (retrieve_author)
    {
        if (entry->owns_author)
            free((void *)entry->author);
        entry->author = file_stats_get_author(file_stats);
        entry->owns_author = 0;
    }
    if (entry->owns_group)
        free((void *)entry->group);
    entry->group = file_stats_get_group(file_stats);
    entry->owns_group = 0;
    file_entry_set_link_target(entry, file_stats_get_target_pointed_by_link(file_stats));
    file_entry_set_acl_type(entry, file_stats_get_acl_type(file_stats));
}

t_file_entry_array *file_entry_array_create(void)
{
    t_file_entry_array *file_entry_array = ft_safe_calloc(1, sizeof(t_file_entry_array));

    file_entry_array->entries = ft_safe_calloc(DEFAULT_CAPACITY + 1, sizeof(t_file_entry *));
    file_entry_array->count = 0;
    file_entry_array->biggest_date_width = 1;
    file_entry_array->max_capacity = DEFAULT_CAPACITY;

    return file_entry_array;
}

const char *file_entry_get_name(const t_file_entry *file_entry)
{
    if (file_entry == NULL)
        return NULL;

    return file_entry->name;
}

size_t file_entry_get_name_length(const t_file_entry *file_entry)
{
    return file_entry == NULL ? 0 : file_entry->name_length;
}

void file_entry_set_name(t_file_entry *entry, const char *name)
{
    if (entry == NULL || !ft_is_valid_path(name))
        return;

    const size_t length = ft_strlen(name);
    char *copy = ft_safe_calloc(length + 1, sizeof(char));
    ft_memcpy(copy, name, length);

    if (entry->path == NULL)
        entry->path = entry->name;
    else
        free(entry->name);
    entry->name = copy;
    entry->name_length = length;
}

const char *file_entry_get_path(const t_file_entry *file_entry)
{
    if (file_entry == NULL)
        return NULL;

    return file_entry->path == NULL ? file_entry->name : file_entry->path;
}

void file_entry_set_path(t_file_entry *entry, const char *path)
{
    if (entry == NULL || !ft_is_valid_path(path))
        return;

    file_entry_take_path(entry, ft_safe_strdup(path));
}

void file_entry_take_path(t_file_entry *entry, char *path)
{
    if (entry == NULL)
    {
        free(path);
        return;
    }

    free(entry->path);
    entry->path = path;
}

long file_entry_get_blocks(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->blocks;
}

void file_entry_set_blocks(t_file_entry *entry, const long blocks)
{
    if (entry == NULL)
        return ;

    entry->blocks = blocks;
}

t_permissions file_entry_get_permissions(const t_file_entry *entry)
{
    if (entry == NULL)
        return PERM_NONE;

    return entry->permissions;
}

void file_entry_set_permissions(t_file_entry *entry, const t_permissions permissions)
{
    if (entry == NULL)
        return ;

    entry->permissions = permissions;
}

t_file_type file_entry_get_file_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_TYPE_UNKNOWN;

    return entry->type;
}

void file_entry_set_file_type(t_file_entry *entry, const t_file_type file_type)
{
    if (entry == NULL || file_type == FILE_TYPE_NONE)
        return ;

    entry->type = file_type;
}

t_file_acl_type file_entry_get_acl_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_ACL_UNKNOWN;

    return entry->acl_type;
}

void file_entry_set_acl_type(t_file_entry *entry, const t_file_acl_type acl_type)
{
    if (entry == NULL)
        return;

    entry->acl_type = acl_type;
}

unsigned long file_entry_get_link_count(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->link_count;
}

void file_entry_set_link_count(t_file_entry *entry, const unsigned long link_count)
{
    if (entry == NULL)
        return ;

    entry->link_count = link_count;
}

const char *file_entry_get_author(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->author;
}

void file_entry_set_author(t_file_entry *entry, const char *author)
{
    if (entry == NULL || author == NULL)
        return ;

    char *copy = ft_safe_strdup(author);
    if (entry->owns_author)
        free((void *)entry->author);
    entry->author = copy;
    entry->owns_author = 1;
}

const char *file_entry_get_group(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->group;
}

void file_entry_set_group(t_file_entry *entry, const char *group)
{
    if (entry == NULL || group == NULL)
        return ;

    char *copy = ft_safe_strdup(group);
    if (entry->owns_group)
        free((void *)entry->group);
    entry->group = copy;
    entry->owns_group = 1;
}

long file_entry_get_size(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->size;
}

void file_entry_set_size(t_file_entry *entry, const long size)
{
    if (entry == NULL)
        return ;

    entry->size = size;
}

t_device file_entry_get_device(const t_file_entry *entry)
{
    if (entry == NULL)
        return (t_device){0};

    return entry->device;
}

void file_entry_set_device(t_file_entry *entry, const t_device device)
{
    if (entry == NULL)
        return ;

    entry->device = device;
}

t_date file_entry_get_modification_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return (t_date){0};

    return entry->modification_date;
}

t_date file_entry_get_access_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return (t_date){0};

    return entry->access_date;
}

void file_entry_set_modification_date(t_file_entry *entry, const t_date modification_date)
{
    if (entry == NULL)
        return ;

    entry->modification_date = modification_date;
}

const char *file_entry_get_link_target(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->target;
}

void file_entry_set_link_target(t_file_entry *entry, const char *target)
{
    if (entry == NULL || entry->type != FILE_TYPE_SYMLINK || !ft_is_valid_path(target))
        return ;

    free(entry->target);
    entry->target = ft_safe_strdup(target);
}

const t_file_entry *file_entry_array_get_at(const t_file_entry_array *file_entry_array, const unsigned int index)
{
    if (file_entry_array == NULL || index >= file_entry_array->count)
        return NULL;

    return file_entry_array->entries[index];
}

static void include_entry_widths(t_file_entry_array *array, const t_file_entry *entry)
{
    if (entry->acl_type != FILE_ACL_NONE)
        array->has_acl = 1;

    if (entry->link_count > array->biggest_link_count)
        array->biggest_link_count = entry->link_count;

    const size_t author_width = entry->author != NULL ? ft_strlen(entry->author) : 0;
    if (author_width > array->biggest_author_width)
        array->biggest_author_width = author_width;

    const size_t group_width = entry->group != NULL ? ft_strlen(entry->group) : 0;
    if (group_width > array->biggest_group_width)
        array->biggest_group_width = group_width;

    if (entry->size > array->biggest_size)
        array->biggest_size = entry->size;

    if (entry->type == FILE_TYPE_CHARDEVICE || entry->type == FILE_TYPE_BLOCKDEVICE)
    {
        const size_t device_width = count_unsigned_digits(entry->device.major) + count_unsigned_digits(entry->device.minor);
        if (device_width > array->biggest_device_width)
            array->biggest_device_width = device_width;
    }

    if (entry->type != FILE_TYPE_UNKNOWN)
        array->biggest_date_width = 12;
}

void file_entry_array_push(t_file_entry_array *array, t_file_entry *entry)
{
    if (array == NULL || entry == NULL)
        return;

    if (array->count >= array->max_capacity)
        increase_entries_capacity(array);
    array->entries[array->count] = entry;
    array->count++;
    array->total_blocks += entry->blocks;
    include_entry_widths(array, entry);
}

void file_entry_array_update_widths_from_stats(t_file_entry_array *array, t_file_stats *stats, const int retrieve_author)
{
    if (array == NULL || array->count == 0 || stats == NULL)
        return;

    const t_file_entry entry = {
        .type = file_stats_get_file_type(stats),
        .acl_type = file_stats_get_acl_type(stats),
        .link_count = file_stats_get_link_count(stats),
        .author = retrieve_author ? file_stats_get_author(stats) : NULL,
        .group = file_stats_get_group(stats),
        .size = file_stats_get_size(stats),
        .device = file_stats_get_device(stats)
    };
    include_entry_widths(array, &entry);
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

size_t file_entry_array_get_biggest_link_count(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL || file_entry_array->count == 0)
        return 0;

    return count_unsigned_digits(file_entry_array->biggest_link_count);
}

size_t file_entry_array_get_biggest_author_width(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->biggest_author_width;
}

size_t file_entry_array_get_biggest_group_width(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->biggest_group_width;
}

size_t file_entry_array_get_biggest_size(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL || file_entry_array->count == 0)
        return 0;

    return count_unsigned_digits((unsigned long)file_entry_array->biggest_size);
}

size_t file_entry_array_get_biggest_device_width(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->biggest_device_width;
}

size_t file_entry_array_get_biggest_date_width(const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return 0;

    return file_entry_array->biggest_date_width;
}

void file_entry_array_sort(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return ;

    t_comparator_fn comparator = compare_by_entry_name;
    if (parsed_arguments_get_sort_type(parsed_arguments) == SORT_TIME)
        comparator = parsed_arguments_get_time_type(parsed_arguments) == TIME_ATIME
            ? compare_by_entry_access_time
            : compare_by_entry_modification_time;

    sort_pointer_array(parsed_arguments, (void **) file_entry_array->entries, comparator);
}

void file_entry_destroy(t_file_entry **file_entry)
{
    if (file_entry == NULL || *file_entry == NULL)
        return;

    free((*file_entry)->name);
    free((*file_entry)->path);
    if ((*file_entry)->owns_author)
        free((void *)(*file_entry)->author);
    if ((*file_entry)->owns_group)
        free((void *)(*file_entry)->group);
    free((*file_entry)->target);
    free((*file_entry));
    *file_entry = NULL;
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
