#pragma once

#include "option_types.h"

typedef struct s_listing_options
{
    t_format format;
    t_sort_policy sort;
    int print_owner;
    int filter_hidden_files;
    int immediate_dirs;
    int recursion;
    int color_files;
    int dereference_symlinks;
    int stdout_is_terminal;
} t_listing_options;

typedef struct s_options_parse_result
{
    t_listing_options options;
    int option_argument_count;
    char invalid_option;
} t_options_parse_result;

t_options_parse_result options_parse(const char *const *arguments);
int options_is_option_argument(const char *argument);
