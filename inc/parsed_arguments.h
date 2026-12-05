#pragma once

#include "result.h"
#include "option_types.h"
#include "file_operands.h"

typedef struct s_parsed_arguments t_parsed_arguments;

t_result *parse_arguments(int num_of_arguments, const char *const *arguments);
const t_file_operands *parsed_arguments_get_operands(const t_parsed_arguments *arguments);
t_metadata_level parsed_arguments_get_metadata_level(const t_parsed_arguments *arguments);
t_format parsed_arguments_get_format(const t_parsed_arguments *arguments);
t_sort_policy parsed_arguments_get_sort_policy(const t_parsed_arguments *arguments);
t_sort_type parsed_arguments_get_sort_type(const t_parsed_arguments *arguments);
t_time_type parsed_arguments_get_time_type(const t_parsed_arguments *arguments);
int parsed_arguments_should_print_owner(const t_parsed_arguments *arguments);
int parsed_arguments_should_reverse_sort(const t_parsed_arguments *arguments);
int parsed_arguments_should_filter_hidden_files(const t_parsed_arguments *arguments);
int parsed_arguments_should_recurse(const t_parsed_arguments *arguments);
int parsed_arguments_should_color_files(const t_parsed_arguments *arguments);
int parsed_arguments_is_stdout_a_tty(const t_parsed_arguments *arguments);
int parsed_arguments_is_file_operand(const t_parsed_arguments *arguments, const char *file);
int parsed_arguments_has_multiple_file_operands(const t_parsed_arguments *arguments);
int parsed_arguments_has_directory_file_operands(const t_parsed_arguments *arguments);
int parsed_arguments_has_mixed_types_file_operands(const t_parsed_arguments *arguments);
void parsed_arguments_destroy(t_parsed_arguments **arguments);
