#include <stddef.h>
#include "options.h"
#include "libft.h"
#include "terminal.h"

#define COLOR_OPTION "--color"

static int parse_short_option(t_listing_options *options, t_sort_type *sort_option, const char flag)
{
    switch (flag)
    {
        case 'C': options->format = FORMAT_COLUMNS; break;
        case 'l': options->format = FORMAT_LONG; break;
        case 'g':
            options->format = FORMAT_LONG;
            options->print_owner = 0;
            break;
        case 't': *sort_option = SORT_TIME; break;
        case 'U': *sort_option = SORT_NONE; break;
        case 'f':
            *sort_option = SORT_NONE;
            options->filter_hidden_files = 0;
            break;
        case 'u': options->sort.time_type = TIME_ATIME; break;
        case 'r': options->sort.reverse = 1; break;
        case 'a': options->filter_hidden_files = 0; break;
        case 'd': options->immediate_dirs = 1; break;
        case 'R': options->recursion = 1; break;
        default: return 0;
    }
    return 1;
}

static void resolve_options(t_listing_options *options, const t_sort_type sort_option)
{
    if (sort_option != SORT_NOT_SET)
        options->sort.type = sort_option;
    else if (options->format != FORMAT_LONG && options->sort.time_type == TIME_ATIME)
        options->sort.type = SORT_TIME;

    if (options->immediate_dirs)
        options->recursion = 0;

    options->dereference_symlinks = !options->immediate_dirs && options->format != FORMAT_LONG;

    options->stdout_is_terminal = options->format != FORMAT_LONG && terminal_stdout_is_terminal();
    if (options->stdout_is_terminal)
        options->format = FORMAT_COLUMNS;
}

static t_options get_default_options(void)
{
    return (t_options){
        .listing = {
            .format = FORMAT_SINGLE_COLUMN,
            .sort = {
                .type = SORT_NAME,
                .time_type = TIME_MTIME,
                .reverse = 0
            },
            .print_owner = 1,
            .filter_hidden_files = 1
        },
        .option_argument_count = 0,
        .invalid_option = '\0'
    };
}

t_metadata_level options_get_metadata_level(const t_listing_options *options)
{
    if (options == NULL || options->format != FORMAT_LONG)
        return METADATA_BASIC;
    if (options->print_owner)
        return METADATA_WITH_OWNER;
    return METADATA_WITHOUT_OWNER;
}

int options_is_option_argument(const char *argument)
{
    return argument != NULL && argument[0] == '-' && argument[1] != '\0';
}

t_options options_parse(const char *const *arguments)
{
    t_sort_type sort_option = SORT_NOT_SET;
    t_options result = get_default_options();

    for (int i = 0; arguments != NULL && arguments[i] != NULL; i++)
    {
        if (!options_is_option_argument(arguments[i]))
            continue;

        result.option_argument_count++;
        if (ft_are_string_equals(arguments[i], COLOR_OPTION))
        {
            result.listing.color_files = 1;
            continue;
        }

        for (int j = 1; arguments[i][j] != '\0'; j++)
        {
            if (parse_short_option(&result.listing, &sort_option, arguments[i][j]))
                continue;

            result.invalid_option = arguments[i][j];
            return result;
        }
    }

    resolve_options(&result.listing, sort_option);
    return result;
}
