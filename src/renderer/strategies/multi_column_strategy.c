#include <stdlib.h>
#include "parsed_arguments.h"
#include "file_entry_array.h"
#include "terminal.h"
#include "libft.h"
#include "render_strategies.h"
#include "render_colors.h"

#define DEFAULT_TERMINAL_WIDTH 80
#define MINIMUM_COLUMN_WIDTH 3
#define COLUMN_SEPARATOR_WIDTH 2

typedef struct s_column_info
{
    size_t columns;
    size_t rows;
    size_t *widths;
    size_t line_width;
    int valid;
} t_column_info;

typedef struct s_column_layout
{
    const t_file_entry_array *entries;
    unsigned int count;
    size_t terminal_width;
    size_t candidates;
    t_column_info *infos;
} t_column_layout;

static size_t get_terminal_width(const t_parsed_arguments *parsed_arguments)
{
    if (!parsed_arguments_is_stdout_a_tty(parsed_arguments))
        return DEFAULT_TERMINAL_WIDTH;

    const size_t width = terminal_get_stdout_width();

    return width == 0 ? DEFAULT_TERMINAL_WIDTH : width;
}

static size_t get_maximum_column_count(const unsigned int file_count, const size_t terminal_width)
{
    const size_t fitting_columns = terminal_width / MINIMUM_COLUMN_WIDTH;

    return ft_max(1, ft_min(file_count, fitting_columns));
}

static size_t get_row_count(const unsigned int file_count, const size_t column_count)
{
    return file_count / column_count + (file_count % column_count != 0);
}

static void measure_columns(const t_column_layout *layout)
{
    for (size_t i = 0; i < layout->candidates; i++)
    {
        t_column_info *info = &layout->infos[i];

        info->columns = i + 1;
        info->rows = get_row_count(layout->count, info->columns);
        info->valid = 1;
        info->line_width = COLUMN_SEPARATOR_WIDTH * i;
        info->widths = ft_safe_calloc(info->columns, sizeof(size_t));
    }

    for (unsigned int index = 0; index < layout->count; index++)
    {
        const size_t width = file_entry_get_name_length(file_entry_array_get_at(layout->entries, index));

        for (size_t i = 0; i < layout->candidates; i++)
        {
            t_column_info *info = &layout->infos[i];
            if (!info->valid)
                continue;
            const size_t column = index / info->rows;
            if (width <= info->widths[column])
                continue;
            info->line_width += width - info->widths[column];
            info->widths[column] = width;
            info->valid = info->line_width <= layout->terminal_width;
        }
    }
}

static void destroy_column_infos(t_column_info *column_infos, const size_t maximum_column_count)
{
    for (size_t i = 0; i < maximum_column_count; i++)
        free(column_infos[i].widths);
    free(column_infos);
}

static const t_column_info *get_winning_column_info(const t_column_info *column_infos, const size_t maximum_column_count)
{
    for (size_t i = maximum_column_count; i > 0; i--)
    {
        if (column_infos[i - 1].valid)
            return &column_infos[i - 1];
    }

    return NULL;
}

static size_t get_last_column_with_entry(const unsigned int file_count, const size_t row_index, const size_t row_count, const size_t column_count)
{
    size_t last_column = column_count;

    while (last_column > 0)
    {
        const size_t column_index = last_column - 1;

        if (column_index * row_count + row_index < file_count)
            return column_index;
        last_column--;
    }

    return 0;
}

static void print_entries_in_columns(const t_parsed_arguments *parsed_arguments, const t_column_layout *layout, const t_column_info *info)
{
    const size_t row_count = info->rows;

    for (size_t row = 0; row < row_count; row++)
    {
        const size_t last_column = get_last_column_with_entry(layout->count, row, row_count, info->columns);

        for (size_t column = 0; column <= last_column; column++)
        {
            const size_t file_index = column * row_count + row;
            const t_file_entry *entry = file_entry_array_get_at(layout->entries, file_index);

            render_colors_print_name(parsed_arguments, entry);
            if (column < last_column)
                render_padding(info->widths[column] - file_entry_get_name_length(entry) + COLUMN_SEPARATOR_WIDTH);
        }
        ft_printf("\n");
    }
}

static t_column_layout create_column_layout(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array, const unsigned int file_count)
{
    const size_t terminal_width = get_terminal_width(parsed_arguments);
    const size_t maximum_column_count = get_maximum_column_count(file_count, terminal_width);
    t_column_info *column_infos = ft_safe_calloc(maximum_column_count, sizeof(t_column_info));

    return (t_column_layout){
        .entries = file_entry_array,
        .count = file_count,
        .terminal_width = terminal_width,
        .candidates = maximum_column_count,
        .infos = column_infos
    };
}

void multi_column_strategy(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array)
{
    if (file_entry_array == NULL)
        return;

    const unsigned int file_count = file_entry_array_get_length(file_entry_array);
    if (file_count == 0)
        return;

    const t_column_layout layout = create_column_layout(parsed_arguments, file_entry_array, file_count);
    measure_columns(&layout);
    const t_column_info *winner = get_winning_column_info(layout.infos, layout.candidates);
    if (winner == NULL)
        single_column_strategy(parsed_arguments, file_entry_array);
    else
        print_entries_in_columns(parsed_arguments, &layout, winner);

    destroy_column_infos(layout.infos, layout.candidates);
}
