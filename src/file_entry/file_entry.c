#include <stdlib.h>
#include "file_entry.h"
#include "libft.h"
#include "path_builder.h"

struct s_file_entry
{
    char *name;
    size_t name_length;
    char *path;
    t_file_info info;
    char *target;
};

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

    return compare_dated_names(file_entry_get_modification_date(first), file_entry_get_modification_date(second), first->name, second->name);
}

static int compare_by_entry_access_time(const void *first_item, const void *second_item)
{
    const t_file_entry *first = first_item;
    const t_file_entry *second = second_item;

    return compare_dated_names(file_entry_get_access_date(first), file_entry_get_access_date(second), first->name, second->name);
}

static int file_info_is_valid(const t_file_info *info)
{
    return info != NULL && info->type != FILE_TYPE_UNKNOWN;
}

t_file_entry *file_entry_create_with_info(const char *name, const t_file_info *info)
{
    if (!ft_is_valid_path(name))
        return NULL;

    t_file_entry *entry = ft_safe_calloc(1, sizeof(t_file_entry));
    file_entry_set_name(entry, name);
    entry->info.type = FILE_TYPE_UNKNOWN;
    if (info != NULL)
        entry->info = *info;

    return entry;
}

t_file_entry *file_entry_create(const char *name)
{
    return file_entry_create_with_info(name, NULL);
}

const t_file_info *file_entry_get_info(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return &entry->info;
}

t_file_entry *file_entry_create_from_stats(const char *file_name, const t_file_stats *file_stats)
{
    t_file_entry *file_entry = file_entry_create(file_name);

    file_entry_apply_basic_metadata(file_entry, file_stats);

    return file_entry;
}

void file_entry_apply_basic_metadata(t_file_entry *entry, const t_file_stats *file_stats)
{
    if (entry == NULL || file_stats == NULL)
        return;

    const t_file_info *info = file_stats_get_info(file_stats);
    entry->info.blocks = info->blocks;
    entry->info.permissions = info->permissions;
    entry->info.type = info->type;
    entry->info.link_count = info->link_count;
    entry->info.size = info->size;
    entry->info.device = info->device;
    entry->info.modification_date = info->modification_date;
    entry->info.access_date = info->access_date;
}

void file_entry_apply_optional_metadata(t_file_entry *entry, const t_file_stats *file_stats, const int retrieve_author)
{
    if (entry == NULL || file_stats == NULL)
        return;

    if (retrieve_author)
        entry->info.author = file_stats_get_author(file_stats);
    entry->info.group = file_stats_get_group(file_stats);
    file_entry_set_link_target(entry, file_stats_get_link_target(file_stats));
    entry->info.acl_type = file_stats_get_acl_type(file_stats);
}

const char *file_entry_get_name(const t_file_entry *file_entry)
{
    if (file_entry == NULL)
        return NULL;

    return file_entry->name;
}

size_t file_entry_get_name_length(const t_file_entry *file_entry)
{
    if (file_entry == NULL)
        return 0;

    return file_entry->name_length;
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

    if (file_entry->path == NULL)
        return file_entry->name;

    return file_entry->path;
}

void file_entry_set_path(t_file_entry *entry, const char *path)
{
    if (entry == NULL || !ft_is_valid_path(path))
        return;

    file_entry_set_owned_path(entry, ft_safe_strdup(path));
}

void file_entry_set_owned_path(t_file_entry *entry, char *path)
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

    return entry->info.blocks;
}

t_permissions file_entry_get_permissions(const t_file_entry *entry)
{
    if (entry == NULL)
        return PERM_NONE;

    return entry->info.permissions;
}

t_file_type file_entry_get_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_TYPE_UNKNOWN;

    return entry->info.type;
}

int file_entry_is_valid(const t_file_entry *entry)
{
    return file_info_is_valid(file_entry_get_info(entry));
}

void file_entry_set_type(t_file_entry *entry, const t_file_type file_type)
{
    if (entry == NULL || file_type == FILE_TYPE_NONE)
        return ;

    entry->info.type = file_type;
}

t_file_acl_type file_entry_get_acl_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_ACL_UNKNOWN;

    return entry->info.acl_type;
}

unsigned long file_entry_get_link_count(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->info.link_count;
}

const char *file_entry_get_author(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->info.author;
}

const char *file_entry_get_group(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->info.group;
}

long file_entry_get_size(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->info.size;
}

t_device file_entry_get_device(const t_file_entry *entry)
{
    if (entry == NULL)
        return (t_device){0};

    return entry->info.device;
}

t_date file_entry_get_modification_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return date_empty();

    return entry->info.modification_date;
}

t_date file_entry_get_access_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return date_empty();

    return entry->info.access_date;
}

const char *file_entry_get_link_target(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->target;
}

void file_entry_set_link_target(t_file_entry *entry, const char *target)
{
    if (entry == NULL || entry->info.type != FILE_TYPE_SYMLINK || !ft_is_valid_path(target))
        return ;

    free(entry->target);
    entry->target = ft_safe_strdup(target);
}

t_comparator_fn file_entry_get_comparator(const t_sort_policy policy)
{
    return sort_get_comparator(policy, compare_by_entry_name, compare_by_entry_modification_time, compare_by_entry_access_time);
}

int file_entry_can_be_recursed(const t_file_entry *entry)
{
    return entry != NULL
           && entry->info.type == FILE_TYPE_DIRECTORY
           && !ft_are_string_equals(entry->name, CURRENT_DIRECTORY)
           && !ft_are_string_equals(entry->name, PARENT_DIRECTORY);
}

void file_entry_destroy(t_file_entry **file_entry)
{
    if (file_entry == NULL || *file_entry == NULL)
        return;

    free((*file_entry)->name);
    free((*file_entry)->path);
    free((*file_entry)->target);
    free((*file_entry));
    *file_entry = NULL;
}
