#pragma once

#include "file_stats.h"
#include "options.h"

typedef struct s_file_operands t_file_operands;

typedef enum e_operand_group
{
    OPERANDS_ORIGINAL,
    OPERANDS_FILES,
    OPERANDS_DIRECTORIES
} t_operand_group;

typedef struct s_operand
{
    const char *name;
    t_file_stats *stats;
} t_operand;

t_file_operands *file_operands_parse(const char *const *arguments, int num_of_operands, t_listing_options options);
size_t file_operands_get_count(const t_file_operands *operands, t_operand_group group);
t_operand file_operands_get_at(const t_file_operands *operands, t_operand_group group, size_t index);
int file_operands_contains(const t_file_operands *operands, const char *path);
int file_operands_failed(const t_file_operands *operands);
const char *file_operands_get_failed_path(const t_file_operands *operands);
void file_operands_destroy(t_file_operands **operands_ptr);
