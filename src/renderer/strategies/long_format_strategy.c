#include "parsed_arguments.h"
#include "file_entry_array.h"
#include "render_strategies.h"
#include "render_colors.h"
#include "libft.h"

#define MONTH_COUNT 12
#define DEVICE_SEPARATOR ", "
#define DEVICE_SEPARATOR_WIDTH (sizeof(DEVICE_SEPARATOR) - 1)
#define RECENT_DATE_FORMAT "%s %2d %02d:%02d "
#define OLDER_DATE_FORMAT "%s %2d  %d "
#define BLOCKS_PER_KIB 2
#define UNKNOWN_FIELD "?"
#define TOTAL_FORMAT "total %lu\n"

#define SIX_MONTHS_IN_SECONDS (6 * 30 * 24 * 60 * 60)
#define PERMISSION_COLUMN_COUNT 9
#define MODE_BUFFER_SIZE (PERMISSION_COLUMN_COUNT + 3)

typedef struct s_permission_column
{
    t_permissions permission;
    t_permissions special_permission;
    char character;
    char special_character;
    char special_without_execute;
} t_permission_column;

typedef struct s_column_widths
{
    size_t link_count;
    size_t author;
    int show_author;
    size_t group;
    size_t size;
    size_t date;
} t_column_widths;

typedef struct s_long_listing
{
    const t_parsed_arguments *arguments;
    t_column_widths widths;
    int has_acl;
    t_time_type time_type;
} t_long_listing;

static const char *const MONTH_ABBREVIATIONS[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

static const t_permission_column PERMISSION_COLUMNS[PERMISSION_COLUMN_COUNT] = {
    { PERM_OWNER_READ, PERM_NONE, 'r', 0, 0 },
    { PERM_OWNER_WRITE, PERM_NONE, 'w', 0, 0 },
    { PERM_OWNER_EXECUTE, PERM_SETUID, 'x', 's', 'S' },
    { PERM_GROUP_READ, PERM_NONE, 'r', 0, 0 },
    { PERM_GROUP_WRITE, PERM_NONE, 'w', 0, 0 },
    { PERM_GROUP_EXECUTE, PERM_SETGID, 'x', 's', 'S' },
    { PERM_OTHER_READ, PERM_NONE, 'r', 0, 0 },
    { PERM_OTHER_WRITE, PERM_NONE, 'w', 0, 0 },
    { PERM_OTHER_EXECUTE, PERM_STICKY, 'x', 't', 'T' }
};

static char get_file_type_character(const t_file_type file_type)
{
    switch (file_type)
    {
        case FILE_TYPE_REGULAR: return '-';
        case FILE_TYPE_DIRECTORY: return 'd';
        case FILE_TYPE_BLOCKDEVICE: return 'b';
        case FILE_TYPE_CHARDEVICE: return 'c';
        case FILE_TYPE_SYMLINK: return 'l';
        case FILE_TYPE_FIFO: return 'p';
        case FILE_TYPE_SOCKET: return 's';
        default: return '?';
    }
}

static char get_permission_character(const t_permissions permissions, const t_permission_column column)
{
    if (column.special_permission != PERM_NONE && permissions & column.special_permission)
    {
        if (permissions & column.permission)
            return column.special_character;
        return column.special_without_execute;
    }

    if (permissions & column.permission)
        return column.character;

    return '-';
}

static void print_alignment_padding(const size_t column_width, const size_t value_width)
{
    if (column_width > value_width)
        render_padding(column_width - value_width);
}

static t_column_widths get_column_widths(const t_file_entry_array *entries, const int show_author)
{
    const t_listing_widths measured = file_entry_array_get_widths(entries);

    size_t size_width = measured.size;
    if (measured.device != 0)
        size_width = ft_max(size_width, measured.device + DEVICE_SEPARATOR_WIDTH);

    return (t_column_widths){
        .link_count = measured.links,
        .author = show_author ? measured.author : 0,
        .show_author = show_author,
        .group = measured.group,
        .size = size_width,
        .date = measured.date
    };
}

static char get_acl_character(const t_file_acl_type acl_type)
{
    switch (acl_type)
    {
        case FILE_ACL_REAL: return '+';
        case FILE_ACL_SELINUX_ONLY: return '.';
        case FILE_ACL_UNKNOWN: return '?';
        case FILE_ACL_NONE: return ' ';
    }
    return '?';
}

static void print_mode_string(const t_file_entry *entry, const int has_acl)
{
    const t_permissions permissions = file_entry_get_permissions(entry);
    char mode[MODE_BUFFER_SIZE];
    size_t mode_length = PERMISSION_COLUMN_COUNT + 1;

    mode[0] = get_file_type_character(file_entry_get_type(entry));
    for (size_t i = 0; i < PERMISSION_COLUMN_COUNT; i++)
        mode[i + 1] = get_permission_character(permissions, PERMISSION_COLUMNS[i]);
    if (has_acl)
        mode[mode_length++] = get_acl_character(file_entry_get_acl_type(entry));
    mode[mode_length] = '\0';
    ft_printf("%s ", mode);
}

static void print_link_count(const t_file_entry *entry, const t_column_widths widths)
{
    const unsigned long link_count = file_entry_get_link_count(entry);
    const size_t value_width = ft_count_digits(link_count);

    print_alignment_padding(widths.link_count, value_width);
    ft_printf("%lu ", link_count);
}

static void print_text_with_padding(const char *text, const size_t width)
{
    const char *display_text = text ? text : UNKNOWN_FIELD;
    const size_t text_width = ft_strlen(display_text);

    ft_printf("%s ", display_text);
    print_alignment_padding(width, text_width);
}

static void print_size(const t_file_entry *entry, const t_column_widths widths)
{
    const t_file_type file_type = file_entry_get_type(entry);

    if (file_type == FILE_TYPE_CHARDEVICE || file_type == FILE_TYPE_BLOCKDEVICE)
    {
        const t_device device = file_entry_get_device(entry);
        const size_t device_width = ft_count_digits(device.major) + ft_count_digits(device.minor) + DEVICE_SEPARATOR_WIDTH;

        print_alignment_padding(widths.size, device_width);
        ft_printf("%u, %u ", device.major, device.minor);
        return;
    }

    const long size = file_entry_get_size(entry);
    const size_t size_width = ft_count_digits((unsigned long)size);

    print_alignment_padding(widths.size, size_width);
    ft_printf("%ld ", size);
}

static const char *get_month_abbreviation(const int month)
{
    if (month < 1 || (size_t)month > MONTH_COUNT)
        return UNKNOWN_FIELD;
    return MONTH_ABBREVIATIONS[month - 1];
}

static void print_date(const t_file_entry *entry, const t_time_type time_type)
{
    static time_t recent_cutoff = -1;

    if (recent_cutoff == -1)
        recent_cutoff = date_get_current_time() - SIX_MONTHS_IN_SECONDS;

    const t_date selected = time_type == TIME_ATIME ? file_entry_get_access_date(entry) : file_entry_get_modification_date(entry);
    const t_date date = date_from_time(selected.timestamp);
    const char *month = get_month_abbreviation(date.month);

    if (date.timestamp >= recent_cutoff)
    {
        ft_printf(RECENT_DATE_FORMAT, month, date.day, date.hour, date.minute);
        return;
    }

    ft_printf(OLDER_DATE_FORMAT, month, date.day, date.year);
}

static void print_failed_entry(const t_file_entry *entry, const t_column_widths widths, const int has_acl)
{
    print_mode_string(entry, has_acl);
    print_alignment_padding(widths.link_count, 1);
    ft_printf(UNKNOWN_FIELD " ");
    if (widths.show_author)
        print_text_with_padding(NULL, widths.author);
    print_text_with_padding(NULL, widths.group);
    print_alignment_padding(widths.size, 1);
    ft_printf(UNKNOWN_FIELD " " UNKNOWN_FIELD);
    print_alignment_padding(widths.date, 1);
    ft_printf(" %s\n", file_entry_get_name(entry));
}

static void print_entry(const t_long_listing *listing, const t_file_entry *entry)
{
    const t_column_widths widths = listing->widths;
    if (!file_entry_is_valid(entry))
    {
        print_failed_entry(entry, widths, listing->has_acl);
        return;
    }

    print_mode_string(entry, listing->has_acl);
    print_link_count(entry, widths);
    if (widths.show_author)
        print_text_with_padding(file_entry_get_author(entry), widths.author);
    print_text_with_padding(file_entry_get_group(entry), widths.group);
    print_size(entry, widths);
    print_date(entry, listing->time_type);
    render_colors_print_name(listing->arguments, entry, NAME_WITH_LINK_TARGET);
    ft_printf("\n");
}

static t_long_listing create_long_listing(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array)
{
    const int show_author = parsed_arguments_should_print_owner(parsed_arguments);

    return (t_long_listing){
        .arguments = parsed_arguments,
        .widths = get_column_widths(file_entry_array, show_author),
        .has_acl = file_entry_array_has_acl(file_entry_array),
        .time_type = parsed_arguments_get_time_type(parsed_arguments)
    };
}

void directory_entries_prefix_long_format_strategy(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array)
{
    (void)parsed_arguments;
    const unsigned long total_blocks = ft_ceil_div(file_entry_array_get_total_blocks(file_entry_array), BLOCKS_PER_KIB);

    ft_printf(TOTAL_FORMAT, total_blocks);
}

void long_format_strategy(const t_parsed_arguments *parsed_arguments, const t_file_entry_array *file_entry_array)
{
    const unsigned int count = file_entry_array_get_length(file_entry_array);
    const t_long_listing listing = create_long_listing(parsed_arguments, file_entry_array);

    for (unsigned int i = 0; i < count; i++)
        print_entry(&listing, file_entry_array_get_at(file_entry_array, i));
}
