#pragma once

#include "option_types.h"

typedef struct s_listing_policy
{
    t_format format;
    t_sort_type sort_type;
    t_time_type time_type;
    int print_owner;
    int sort_reverse;
    int filter_hidden_files;
    int immediate_dirs;
    int recursion;
    int color_files;
    int dereference_symlinks;
} t_listing_policy;

typedef struct s_parsed_options
{
    t_listing_policy options;
    int options_amount;
    char invalid_option;
    int stdout_is_terminal;
} t_parsed_options;

t_parsed_options options_parse(const char *const *arguments);
int options_is_option_argument(const char *argument);
