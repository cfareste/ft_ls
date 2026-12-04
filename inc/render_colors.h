#pragma once

#include "file_entry.h"
#include "parsed_arguments.h"

typedef enum e_name_color_format
{
    NAME_ONLY,
    NAME_WITH_LINK_TARGET
} t_name_color_format;

void render_colors_print_name(const t_parsed_arguments *arguments, const t_file_entry *entry, t_name_color_format format);
