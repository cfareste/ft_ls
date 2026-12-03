#include <stdlib.h>
#include "file_operands.h"
#include "sorter.h"
#include "libft.h"
#include "path_builder.h"

struct s_file_operands
{
    t_operand *original;
    size_t count;
    void **files;
    void **directories;
    size_t file_count;
    size_t directory_count;
    int failed;
    const char *failed_path;
};

static int compare_file_operand_entries_by_name(const void *first_item, const void *second_item)
{
    const t_operand *first = first_item;
    const t_operand *second = second_item;

    return ft_strcmp(first->name, second->name);
}

static int compare_file_operand_entries_by_modification_time(const void *first_item, const void *second_item)
{
    const t_operand *first = first_item;
    const t_operand *second = second_item;

    return compare_dated_names(file_stats_get_modification_date(first->stats), file_stats_get_modification_date(second->stats), first->name, second->name);
}

static int compare_file_operand_entries_by_access_time(const void *first_item, const void *second_item)
{
    const t_operand *first = first_item;
    const t_operand *second = second_item;

    return compare_dated_names(file_stats_get_access_date(first->stats), file_stats_get_access_date(second->stats), first->name, second->name);
}

static void load_long_metadata(t_file_operands *operands, const int print_owner)
{
    for (size_t i = 0; i < operands->count; i++)
    {
        t_file_stats *stats = operands->original[i].stats;
        if (stats == NULL)
            continue;
        if (file_stats_load_long(stats, print_owner) == METADATA_FAILED)
        {
            operands->failed = 1;
            if (operands->failed_path == NULL)
                operands->failed_path = operands->original[i].name;
        }
    }
}

static int is_directory_operand(const t_file_type type, const int immediate_dirs)
{
    return type == FILE_TYPE_DIRECTORY && !immediate_dirs;
}

static void group_operands(t_file_operands *operands, const t_listing_policy policy, const int implicit_directory)
{
    size_t directory_count = 0;
    for (size_t i = 0; i < operands->count; i++)
        directory_count += is_directory_operand(file_stats_get_type(operands->original[i].stats), policy.immediate_dirs);
    if (implicit_directory)
        directory_count = 1;

    operands->files = ft_safe_calloc(operands->count, sizeof(void *));
    operands->directories = operands->files + operands->count - directory_count;
    for (size_t i = 0; i < operands->count; i++)
    {
        t_operand *item = &operands->original[i];
        const t_file_type type = file_stats_get_type(item->stats);
        if (implicit_directory || is_directory_operand(type, policy.immediate_dirs))
            operands->directories[operands->directory_count++] = item;
        else if (type != FILE_TYPE_UNKNOWN)
            operands->files[operands->file_count++] = item;
        else
            operands->failed = 1;
    }
}

static void sort_groups(const t_file_operands *set, const t_listing_policy policy)
{
    const t_sort_policy sort = {
        .type = policy.sort_type,
        .time_type = policy.time_type,
        .reverse = policy.sort_reverse
    };
    const t_comparator_fn compare = sort_get_comparator(sort, compare_file_operand_entries_by_name,
        compare_file_operand_entries_by_modification_time, compare_file_operand_entries_by_access_time);
    sort_pointer_array(set->files, set->file_count, sort, compare);
    sort_pointer_array(set->directories, set->directory_count, sort, compare);
}

static void copy_names(const t_file_operands *operands, const char *const *arguments, const int count)
{
    if (count == 0)
    {
        operands->original[0].name = ft_safe_strdup(CURRENT_DIRECTORY);
        return;
    }

    size_t copied = 0;
    for (size_t i = 0; arguments[i]; i++)
    {
        if (!options_is_option_argument(arguments[i]))
            operands->original[copied++].name = ft_safe_strdup(arguments[i]);
    }
}

static void load_basic_metadata(const t_file_operands *operands, const int follow_links)
{
    t_file_stats *(*const load)(const char *) = follow_links ? file_stats_get : file_stats_get_without_following_symlinks;

    for (size_t i = 0; i < operands->count; i++)
        operands->original[i].stats = load(operands->original[i].name);
}

t_file_operands *file_operands_parse(const char *const *arguments, const int num_of_operands, const t_listing_policy policy)
{
    if (num_of_operands < 0 || (num_of_operands > 0 && arguments == NULL))
        return NULL;

    t_file_operands *operands = ft_safe_calloc(1, sizeof(t_file_operands));

    operands->count = ft_max(1, num_of_operands);
    operands->original = ft_safe_calloc(operands->count, sizeof(t_operand));
    copy_names(operands, arguments, num_of_operands);
    const int implicit_directory = num_of_operands == 0 && !policy.immediate_dirs;
    if (!implicit_directory)
        load_basic_metadata(operands, policy.dereference_symlinks);
    if (policy.format == FORMAT_LONG)
        load_long_metadata(operands, policy.print_owner);
    group_operands(operands, policy, implicit_directory);
    sort_groups(operands, policy);

    return operands;
}

size_t file_operands_get_count(const t_file_operands *operands, const t_operand_group group)
{
    if (operands == NULL)
        return 0;
    if (group == OPERANDS_FILES)
        return operands->file_count;
    if (group == OPERANDS_DIRECTORIES)
        return operands->directory_count;
    return operands->count;
}

t_operand file_operands_get_at(const t_file_operands *operands, const t_operand_group group, const size_t index)
{
    if (index >= file_operands_get_count(operands, group))
        return (t_operand){0};
    if (group == OPERANDS_FILES)
        return *(const t_operand *)operands->files[index];
    if (group == OPERANDS_DIRECTORIES)
        return *(const t_operand *)operands->directories[index];
    return operands->original[index];
}

int file_operands_contains(const t_file_operands *operands, const char *path)
{
    if (operands == NULL || !ft_is_valid_path(path))
        return 0;

    for (size_t i = 0; i < operands->count; i++)
    {
        if (ft_are_string_equals(operands->original[i].name, path))
            return 1;
    }

    return 0;
}

int file_operands_failed(const t_file_operands *operands)
{
    return operands == NULL || operands->failed;
}

const char *file_operands_get_failed_path(const t_file_operands *operands)
{
    if (operands == NULL)
        return NULL;

    return operands->failed_path;
}

void file_operands_destroy(t_file_operands **operands_ptr)
{
    if (operands_ptr == NULL || *operands_ptr == NULL)
        return;

    t_file_operands *operands = *operands_ptr;
    for (size_t i = 0; i < operands->count; i++)
    {
        free((void *)operands->original[i].name);
        file_stats_destroy(&operands->original[i].stats);
    }
    free(operands->original);
    free(operands->files);
    free(operands);
    *operands_ptr = NULL;
}
