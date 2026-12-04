#pragma once

#include <stddef.h>
#include "date.h"
#include "option_types.h"

typedef int (*t_comparator_fn)(const void *first_item, const void *second_item);

int compare_dated_names(t_date first, t_date second, const char *first_name, const char *second_name);
t_comparator_fn sort_get_comparator(t_sort_policy policy, t_comparator_fn name, t_comparator_fn modified, t_comparator_fn accessed);
void sort_pointer_array(void **array, size_t count, t_sort_policy policy, t_comparator_fn compare);
