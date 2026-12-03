#include <stddef.h>
#include "options.h"
#include "libft.h"
#include "terminal.h"

#define COLOR_OPTION "--color"

typedef struct s_options
{
    t_parsed_options parsed;
    t_sort_type sort_option;
} t_options;

static int apply_format_or_sort(t_options *options, const char flag)
{
    t_listing_policy *policy = &options->parsed.options;

    switch (flag)
    {
        case 'C': policy->format = FORMAT_COLUMNS; break;
        case 'l': policy->format = FORMAT_LONG; break;
        case 'g':
            policy->format = FORMAT_LONG;
            policy->print_owner = 0;
            break;
        case 't': options->sort_option = SORT_TIME; break;
        case 'U': options->sort_option = SORT_NONE; break;
        case 'f':
            options->sort_option = SORT_NONE;
            policy->filter_hidden_files = 0;
            break;
        default: return 0;
    }
    return 1;
}

static int parse_short_option(t_options *options, const char flag)
{
    t_listing_policy *policy = &options->parsed.options;

    switch (flag)
    {
        case 'u': policy->time_type = TIME_ATIME; break;
        case 'r': policy->sort_reverse = 1; break;
        case 'a': policy->filter_hidden_files = 0; break;
        case 'd': policy->immediate_dirs = 1; break;
        case 'R': policy->recursion = 1; break;
        default: return apply_format_or_sort(options, flag);
    }
    return 1;
}

static void resolve_options(t_listing_policy *options, const t_sort_type sort_option)
{
    if (sort_option != SORT_NOT_SET)
        options->sort_type = sort_option;
    else if (options->format != FORMAT_LONG && options->time_type == TIME_ATIME)
        options->sort_type = SORT_TIME;

    if (options->immediate_dirs)
        options->recursion = 0;

    options->dereference_symlinks = !options->immediate_dirs && options->format != FORMAT_LONG;
}

static t_parsed_options get_default_options(void)
{
    const t_parsed_options parsed_options = {
        .options = {
            .format = FORMAT_SINGLE_COLUMN,
            .sort_type = SORT_NAME,
            .time_type = TIME_MTIME,
            .print_owner = 1,
            .filter_hidden_files = 1,
            .dereference_symlinks = 1
        },
        .options_amount = 0,
        .invalid_option = '\0'
    };

    return parsed_options;
}

static void parse_terminal_options(t_options *options)
{
    options->parsed.stdout_is_terminal = options->parsed.options.format != FORMAT_LONG && terminal_stdout_is_terminal();

    if (options->parsed.stdout_is_terminal)
        options->parsed.options.format = FORMAT_COLUMNS;
}

int options_is_option_argument(const char *argument)
{
    return argument != NULL && argument[0] == '-' && argument[1] != '\0';
}

t_parsed_options options_parse(const char *const *arguments)
{
    t_options options = {
        .parsed = get_default_options(),
        .sort_option = SORT_NOT_SET
    };

    for (int i = 0; arguments != NULL && arguments[i] != NULL; i++)
    {
        if (!options_is_option_argument(arguments[i]))
            continue;

        options.parsed.options_amount++;
        if (ft_are_string_equals(arguments[i], COLOR_OPTION))
        {
            options.parsed.options.color_files = 1;
            continue;
        }

        for (int j = 1; arguments[i][j] != '\0'; j++)
        {
            if (parse_short_option(&options, arguments[i][j]))
                continue;

            options.parsed.invalid_option = arguments[i][j];
            return options.parsed;
        }
    }

    resolve_options(&options.parsed.options, options.sort_option);
    parse_terminal_options(&options);

    return options.parsed;
}
