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

    return ft_clamp_ul(fitting_columns, 1, file_count);
}

static t_column_info create_column_candidate(const size_t file_count, const size_t columns)
{
    const size_t separator_count = columns - 1;

    return (t_column_info){
        .rows = ft_ceil_div(file_count, columns),
        .widths = ft_safe_calloc(columns, sizeof(size_t)),
        .line_width = separator_count * COLUMN_SEPARATOR_WIDTH,
        .valid = 1
    };
}

static size_t get_column_index(const t_column_info *info, const size_t entry_index)
{
    return entry_index / info->rows;
}

static size_t get_entry_index(const t_column_info *info, const size_t row, const size_t column)
{
    return column * info->rows + row;
}

static void include_entry_width(t_column_info *info, const size_t index, const size_t width, const size_t terminal_width)
{
    if (!info->valid)
        return;

    const size_t column = get_column_index(info, index);
    const size_t previous_width = info->widths[column];
    if (width <= previous_width)
        return;

    info->widths[column] = width;
    info->line_width += width - previous_width;
    info->valid = info->line_width <= terminal_width;
}

static void measure_columns(const t_column_layout *layout)
{
    for (size_t i = 0; i < layout->candidates; i++)
        layout->infos[i] = create_column_candidate(layout->count, i + 1);

    for (unsigned int index = 0; index < layout->count; index++)
    {
        const t_file_entry *entry = file_entry_array_get_at(layout->entries, index);
        const size_t width = file_entry_get_name_length(entry);

        for (size_t i = 0; i < layout->candidates; i++)
            include_entry_width(&layout->infos[i], index, width, layout->terminal_width);
    }
}

static void destroy_column_infos(t_column_info *column_infos, const size_t maximum_column_count)
{
    for (size_t i = 0; i < maximum_column_count; i++)
        free(column_infos[i].widths);
    free(column_infos);
}

static const t_column_info *get_widest_fitting_layout(const t_column_info *column_infos, const size_t maximum_column_count)
{
    for (size_t i = maximum_column_count; i > 0; i--)
    {
        if (column_infos[i - 1].valid)
            return &column_infos[i - 1];
    }

    return NULL;
}

static size_t get_columns_in_row(const t_column_info *info, const size_t file_count, const size_t row)
{
    return ft_ceil_div(file_count - row, info->rows);
}

static size_t get_column_padding(const t_column_info *info, const size_t column, const t_file_entry *entry)
{
    const size_t unused_width = info->widths[column] - file_entry_get_name_length(entry);

    return unused_width + COLUMN_SEPARATOR_WIDTH;
}

static void print_entries_in_columns(const t_parsed_arguments *parsed_arguments, const t_column_layout *layout, const t_column_info *info)
{
    for (size_t row = 0; row < info->rows; row++)
    {
        const size_t columns_in_row = get_columns_in_row(info, layout->count, row);

        for (size_t column = 0; column < columns_in_row; column++)
        {
            const size_t file_index = get_entry_index(info, row, column);
            const t_file_entry *entry = file_entry_array_get_at(layout->entries, file_index);

            render_colors_print_name(parsed_arguments, entry, NAME_ONLY);
            if (column + 1 < columns_in_row)
                render_padding(get_column_padding(info, column, entry));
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
    const t_column_info *winner = get_widest_fitting_layout(layout.infos, layout.candidates);
    if (winner == NULL)
        single_column_strategy(parsed_arguments, file_entry_array);
    else
        print_entries_in_columns(parsed_arguments, &layout, winner);

    destroy_column_infos(layout.infos, layout.candidates);
}
