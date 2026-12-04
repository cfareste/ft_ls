#include <stdlib.h>
#include "libft.h"
#include "sorter.h"

typedef struct s_merge
{
    void **buffer;
    t_comparator_fn compare;
    int reverse;
} t_merge;

static void *get_pointer(const unsigned char *array, const size_t index)
{
    void *item;

    ft_memcpy(&item, array + index * sizeof(void *), sizeof(void *));
    return item;
}

static void merge_ranges(unsigned char *array, const size_t count, const size_t middle, const t_merge *merge)
{
    size_t left = 0;
    size_t right = middle;
    size_t output = 0;

    while (left < middle && right < count)
    {
        void *first = get_pointer(array, left);
        void *second = get_pointer(array, right);
        const int comparison = merge->compare(first, second);

        if (merge->reverse ? comparison >= 0 : comparison <= 0)
        {
            merge->buffer[output++] = first;
            left++;
        }
        else
        {
            merge->buffer[output++] = second;
            right++;
        }
    }

    if (left < middle)
        ft_memcpy(merge->buffer + output, array + left * sizeof(void *), (middle - left) * sizeof(void *));
    ft_memcpy(array, merge->buffer, right * sizeof(void *));
}

static void merge_sort(unsigned char *array, const size_t count, const t_merge *merge)
{
    if (count < 2)
        return;

    const size_t middle = count / 2;
    merge_sort(array, middle, merge);
    merge_sort(array + middle * sizeof(void *), count - middle, merge);
    merge_ranges(array, count, middle, merge);
}

int compare_dated_names(const t_date first, const t_date second, const char *first_name, const char *second_name)
{
    const int order = date_compare_newest_first(first, second);

    return order == 0 ? ft_strcmp(first_name, second_name) : order;
}

t_comparator_fn sort_get_comparator(const t_sort_policy policy, const t_comparator_fn name, const t_comparator_fn modified, const t_comparator_fn accessed)
{
    if (policy.type != SORT_TIME)
        return name;

    return policy.time_type == TIME_ATIME ? accessed : modified;
}

void sort_pointer_array(void *array, const size_t count, const t_sort_policy policy, const t_comparator_fn compare)
{
    if (array == NULL || count < 2 || compare == NULL || policy.type == SORT_NONE)
        return;

    const t_merge merge = {
        .buffer = ft_safe_calloc(count, sizeof(void *)),
        .compare = compare,
        .reverse = policy.reverse
    };
    merge_sort(array, count, &merge);
    free(merge.buffer);
}
