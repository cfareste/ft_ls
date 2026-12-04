#include <stdlib.h>
#include "libft.h"
#include "file_entry.h"
#include "path_builder.h"

struct s_file_entry
{
    char *name;
    size_t name_length;
    char *lookup_path;
    t_file_metadata metadata;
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

t_file_entry *file_entry_create(const char *name, const char *lookup_path, const t_file_metadata *metadata)
{
    if (!ft_is_valid_path(name))
        return NULL;

    t_file_entry *entry = ft_safe_calloc(1, sizeof(t_file_entry));

    entry->name_length = ft_strlen(name);
    entry->name = ft_safe_calloc(entry->name_length + 1, sizeof(char));
    ft_memcpy(entry->name, name, entry->name_length);
    entry->lookup_path = ft_safe_strdup(lookup_path);
    if (metadata == NULL)
        entry->metadata.type = FILE_TYPE_UNKNOWN;
    else
    {
        entry->metadata = *metadata;
        entry->metadata.link_target = ft_safe_strdup(metadata->link_target);
    }

    return entry;
}

const t_file_metadata *file_entry_get_metadata(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return &entry->metadata;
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

const char *file_entry_get_path(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;
    if (entry->lookup_path != NULL)
        return entry->lookup_path;
    return entry->name;
}

long file_entry_get_blocks(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->metadata.blocks;
}

t_permissions file_entry_get_permissions(const t_file_entry *entry)
{
    if (entry == NULL)
        return PERM_NONE;

    return entry->metadata.permissions;
}

t_file_type file_entry_get_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_TYPE_UNKNOWN;

    return entry->metadata.type;
}

int file_entry_is_valid(const t_file_entry *entry)
{
    return file_metadata_is_valid(file_entry_get_metadata(entry));
}

void file_entry_set_type(t_file_entry *entry, const t_file_type file_type)
{
    if (entry == NULL || file_type == FILE_TYPE_NONE)
        return ;

    entry->metadata.type = file_type;
}

t_file_acl_type file_entry_get_acl_type(const t_file_entry *entry)
{
    if (entry == NULL)
        return FILE_ACL_UNKNOWN;

    return entry->metadata.acl_type;
}

unsigned long file_entry_get_link_count(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->metadata.link_count;
}

const char *file_entry_get_author(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->metadata.author;
}

const char *file_entry_get_group(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->metadata.group;
}

long file_entry_get_size(const t_file_entry *entry)
{
    if (entry == NULL)
        return 0;

    return entry->metadata.size;
}

t_device file_entry_get_device(const t_file_entry *entry)
{
    if (entry == NULL)
        return (t_device){0};

    return entry->metadata.device;
}

t_date file_entry_get_modification_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return date_empty();

    return entry->metadata.modification_date;
}

t_date file_entry_get_access_date(const t_file_entry *entry)
{
    if (entry == NULL)
        return date_empty();

    return entry->metadata.access_date;
}

const char *file_entry_get_link_target(const t_file_entry *entry)
{
    if (entry == NULL)
        return NULL;

    return entry->metadata.link_target;
}

void file_entry_set_link_target(t_file_entry *entry, const char *target)
{
    if (entry == NULL || entry->metadata.type != FILE_TYPE_SYMLINK || !ft_is_valid_path(target))
        return ;

    char *copy = ft_safe_strdup(target);
    free((void *)entry->metadata.link_target);
    entry->metadata.link_target = copy;
}

t_comparator_fn file_entry_get_comparator(const t_sort_policy policy)
{
    return sort_get_comparator(policy, compare_by_entry_name, compare_by_entry_modification_time, compare_by_entry_access_time);
}

int file_entry_can_be_recursed(const t_file_entry *entry)
{
    return entry != NULL
           && entry->metadata.type == FILE_TYPE_DIRECTORY
           && !ft_are_string_equals(entry->name, CURRENT_DIRECTORY)
           && !ft_are_string_equals(entry->name, PARENT_DIRECTORY);
}

void file_entry_destroy(t_file_entry **file_entry)
{
    if (file_entry == NULL || *file_entry == NULL)
        return;

    free((*file_entry)->name);
    free((*file_entry)->lookup_path);
    free((void *)(*file_entry)->metadata.link_target);
    free((*file_entry));
    *file_entry = NULL;
}
