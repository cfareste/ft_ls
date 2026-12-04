#include <stdlib.h>
#include "parsed_arguments.h"
#include "options.h"
#include "file_operands.h"
#include "sorter.h"
#include "error_reporter.h"
#include "libft.h"

struct s_parsed_arguments
{
    t_listing_options options;
    t_file_operands *operands;
};

static t_result *handle_invalid_option(const char option)
{
    report_invalid_option(option);
    return result_create_failed(NULL, NULL);
}

t_result *parse_arguments(const int num_of_arguments, const char *const *arguments)
{
    if (num_of_arguments < 0 || arguments == NULL)
        return NULL;

    const t_options option_result = options_parse(arguments);
    if (option_result.invalid_option != '\0')
        return handle_invalid_option(option_result.invalid_option);

    t_parsed_arguments *parsed_arguments = ft_safe_calloc(1, sizeof(t_parsed_arguments));
    const int num_of_file_operands = num_of_arguments - option_result.option_argument_count;

    parsed_arguments->options = option_result.options;
    parsed_arguments->operands = file_operands_parse(arguments, num_of_file_operands, parsed_arguments->options);

    if (file_operands_failed(parsed_arguments->operands))
        return result_create_failed(parsed_arguments, NULL);
    return result_create_successful(parsed_arguments);
}

const t_file_operands *parsed_arguments_get_operands(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return NULL;

    return arguments->operands;
}

t_metadata_level parsed_arguments_get_metadata_level(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return METADATA_BASIC;

    return options_get_metadata_level(&arguments->options);
}

t_format parsed_arguments_get_format(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return FORMAT_SINGLE_COLUMN;

    return arguments->options.format;
}

t_sort_policy parsed_arguments_get_sort_policy(const t_parsed_arguments *arguments)
{
    if (arguments != NULL)
        return arguments->options.sort;

    return (t_sort_policy){
        .type = SORT_NAME,
        .time_type = TIME_MTIME,
        .reverse = 0
    };
}

t_sort_type parsed_arguments_get_sort_type(const t_parsed_arguments *arguments)
{
    return parsed_arguments_get_sort_policy(arguments).type;
}

t_time_type parsed_arguments_get_time_type(const t_parsed_arguments *arguments)
{
    return parsed_arguments_get_sort_policy(arguments).time_type;
}

int parsed_arguments_should_print_owner(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return 1;

    return arguments->options.print_owner;
}

int parsed_arguments_should_reverse_sort(const t_parsed_arguments *arguments)
{
    return parsed_arguments_get_sort_policy(arguments).reverse;
}

int parsed_arguments_should_filter_hidden_files(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return 1;

    return arguments->options.filter_hidden_files;
}

int parsed_arguments_should_recurse(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return 0;

    return arguments->options.recursion;
}

int parsed_arguments_should_color_files(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return 0;

    return arguments->options.color_files;
}

int parsed_arguments_is_stdout_a_tty(const t_parsed_arguments *arguments)
{
    if (arguments == NULL)
        return 0;

    return arguments->options.stdout_is_terminal;
}

int parsed_arguments_is_file_operand(const t_parsed_arguments *arguments, const char *file)
{
    return file_operands_contains(parsed_arguments_get_operands(arguments), file);
}

int parsed_arguments_has_multiple_file_operands(const t_parsed_arguments *arguments)
{
    return file_operands_get_count(parsed_arguments_get_operands(arguments), OPERANDS_ORIGINAL) > 1;
}

int parsed_arguments_has_directory_file_operands(const t_parsed_arguments *arguments)
{
    return file_operands_get_count(parsed_arguments_get_operands(arguments), OPERANDS_DIRECTORIES) > 0;
}

int parsed_arguments_has_mixed_types_file_operands(const t_parsed_arguments *arguments)
{
    return parsed_arguments_has_directory_file_operands(arguments)
            && file_operands_get_count(parsed_arguments_get_operands(arguments), OPERANDS_FILES) > 0;
}

void parsed_arguments_destroy(t_parsed_arguments **arguments)
{
    if (arguments == NULL || *arguments == NULL)
        return ;

    file_operands_destroy(&(*arguments)->operands);
    free(*arguments);

    *arguments = NULL;
}
