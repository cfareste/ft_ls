#include <stdlib.h>
#include "sorter.h"
#include "libft.h"

typedef struct s_merge
{
    void **buffer;
    t_comparator_fn compare;
    int reverse;
} t_merge;

static void merge_ranges(void **array, const size_t count, const size_t middle, const t_merge *merge)
{
    size_t left = 0;
    size_t right = middle;
    size_t output = 0;

    while (left < middle && right < count)
    {
        const int comparison = merge->compare(array[left], array[right]);

        if (merge->reverse ? comparison >= 0 : comparison <= 0)
            merge->buffer[output++] = array[left++];
        else
            merge->buffer[output++] = array[right++];
    }

    while (left < middle)
        merge->buffer[output++] = array[left++];
    while (right < count)
        merge->buffer[output++] = array[right++];

    ft_memcpy(array, merge->buffer, count * sizeof(void *));
}

static void merge_sort(void **array, const size_t count, const t_merge *merge)
{
    if (count < 2)
        return;

    const size_t middle = count / 2;
    merge_sort(array, middle, merge);
    merge_sort(array + middle, count - middle, merge);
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

void sort_pointer_array(void **array, const size_t count, const t_sort_policy policy, const t_comparator_fn compare)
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
