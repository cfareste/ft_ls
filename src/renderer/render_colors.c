#include "parsed_arguments.h"
#include "file_entry.h"
#include "render_colors.h"
#include "libft.h"

#define COLOR_NORMAL ""
#define COLOR_DIRECTORY "\033[01;34m"
#define COLOR_SYMLINK "\033[01;36m"
#define COLOR_FIFO "\033[40;33m"
#define COLOR_SOCKET "\033[01;35m"
#define COLOR_DEVICE "\033[40;33;01m"
#define COLOR_ORPHAN "\033[40;31;01m"
#define COLOR_SETUID "\033[37;41m"
#define COLOR_SETGID "\033[30;43m"
#define COLOR_STICKY_OTHER_WRITABLE "\033[30;42m"
#define COLOR_OTHER_WRITABLE "\033[34;42m"
#define COLOR_STICKY "\033[37;44m"
#define COLOR_EXECUTABLE "\033[01;32m"
#define COLOR_ARCHIVE "\033[01;31m"
#define COLOR_IMAGE "\033[01;35m"
#define COLOR_AUDIO "\033[00;36m"
#define COLOR_TEMPORARY "\033[00;90m"
#define COLOR_RESET "\033[0m"

#define EXTENSION_COLOR_COUNT 21
#define FILE_TYPE_COLOR_COUNT (FILE_TYPE_SOCKET + 1)
#define EXTENSION_COLOR(suffix, color) { suffix, sizeof(suffix) - 1, color }

typedef struct s_extension_color
{
    const char *suffix;
    size_t length;
    const char *color;
} t_extension_color;

static int has_permission(const t_permissions permissions, const t_permissions permission)
{
    return (permissions & permission) != 0;
}

static const char *get_extension_color(const char *name, const size_t name_length)
{
    static const t_extension_color extensions[EXTENSION_COLOR_COUNT] = {
        EXTENSION_COLOR(".zip", COLOR_ARCHIVE),
        EXTENSION_COLOR(".tar", COLOR_ARCHIVE),
        EXTENSION_COLOR(".gz", COLOR_ARCHIVE),
        EXTENSION_COLOR(".rar", COLOR_ARCHIVE),
        EXTENSION_COLOR(".7z", COLOR_ARCHIVE),
        EXTENSION_COLOR(".jpg", COLOR_IMAGE),
        EXTENSION_COLOR(".jpeg", COLOR_IMAGE),
        EXTENSION_COLOR(".png", COLOR_IMAGE),
        EXTENSION_COLOR(".gif", COLOR_IMAGE),
        EXTENSION_COLOR(".mp4", COLOR_IMAGE),
        EXTENSION_COLOR(".ppm", COLOR_IMAGE),
        EXTENSION_COLOR(".mp3", COLOR_AUDIO),
        EXTENSION_COLOR(".wav", COLOR_AUDIO),
        EXTENSION_COLOR(".ogg", COLOR_AUDIO),
        EXTENSION_COLOR(".flac", COLOR_AUDIO),
        EXTENSION_COLOR(".aac", COLOR_AUDIO),
        EXTENSION_COLOR(".tmp", COLOR_TEMPORARY),
        EXTENSION_COLOR(".bak", COLOR_TEMPORARY),
        EXTENSION_COLOR(".swp", COLOR_TEMPORARY),
        EXTENSION_COLOR(".old", COLOR_TEMPORARY),
        EXTENSION_COLOR("~", COLOR_TEMPORARY)
    };

    for (size_t i = 0; i < EXTENSION_COLOR_COUNT; i++)
    {
        const t_extension_color *extension = &extensions[i];

        if (name_length >= extension->length
            && ft_memcmp(name + name_length - extension->length, extension->suffix, extension->length) == 0)
            return extension->color;
    }

    return COLOR_NORMAL;
}

static const char *get_regular_file_color(const char *name, const size_t name_length, const t_permissions permissions)
{
    if (has_permission(permissions, PERM_SETUID))
        return COLOR_SETUID;
    if (has_permission(permissions, PERM_SETGID))
        return COLOR_SETGID;
    if (has_permission(permissions, PERM_OWNER_EXECUTE)
        || has_permission(permissions, PERM_GROUP_EXECUTE)
        || has_permission(permissions, PERM_OTHER_EXECUTE))
        return COLOR_EXECUTABLE;
    return get_extension_color(name, name_length);
}

static const char *directory_color(const t_permissions permissions)
{
    const int sticky = has_permission(permissions, PERM_STICKY);

    if (has_permission(permissions, PERM_OTHER_WRITE))
        return sticky ? COLOR_STICKY_OTHER_WRITABLE : COLOR_OTHER_WRITABLE;

    return sticky ? COLOR_STICKY : COLOR_DIRECTORY;
}

static const char *get_file_color(const char *name, const size_t length, const t_file_type type, const t_permissions permissions)
{
    static const char *const colors[FILE_TYPE_COLOR_COUNT] = {
        [FILE_TYPE_NONE] = COLOR_NORMAL, [FILE_TYPE_UNKNOWN] = COLOR_NORMAL,
        [FILE_TYPE_CHARDEVICE] = COLOR_DEVICE, [FILE_TYPE_BLOCKDEVICE] = COLOR_DEVICE,
        [FILE_TYPE_FIFO] = COLOR_FIFO, [FILE_TYPE_SYMLINK] = COLOR_SYMLINK,
        [FILE_TYPE_SOCKET] = COLOR_SOCKET
    };

    if (type == FILE_TYPE_DIRECTORY)
        return directory_color(permissions);
    if (type == FILE_TYPE_REGULAR)
        return get_regular_file_color(name, length, permissions);
    if ((unsigned)type >= FILE_TYPE_COLOR_COUNT)
        return COLOR_NORMAL;

    return colors[type];
}

static const char *get_stats_color(const char *name, const t_file_stats *stats)
{
    return get_file_color(name, ft_strlen(name), file_stats_get_file_type(stats), file_stats_get_permissions(stats));
}

static void print_colored_text(const char *text, const char *color)
{
    if (color == NULL || color[0] == '\0')
    {
        ft_printf("%s", text);
        return;
    }

    ft_printf("%s%s%s", color, text, COLOR_RESET);
}

static t_file_stats *get_link_target_stats(const t_file_entry *entry)
{
    return file_stats_get_following_symlinks(file_entry_get_path(entry));
}

static const char *get_entry_color(const t_file_entry *entry, t_file_stats **target_stats)
{
    if (file_entry_get_file_type(entry) != FILE_TYPE_SYMLINK)
        return get_file_color(
            file_entry_get_name(entry),
            file_entry_get_name_length(entry),
            file_entry_get_file_type(entry),
            file_entry_get_permissions(entry));

    *target_stats = get_link_target_stats(entry);
    if (*target_stats == NULL)
        return COLOR_ORPHAN;
    return COLOR_SYMLINK;
}

void render_colors_print_name(const t_parsed_arguments *parsed_arguments, const t_file_entry *entry)
{
    if (entry == NULL)
        return;
    if (!parsed_arguments_should_color_files(parsed_arguments))
    {
        ft_printf("%s", file_entry_get_name(entry));
        return;
    }

    t_file_stats *target_stats = NULL;
    const char *color = get_entry_color(entry, &target_stats);
    print_colored_text(file_entry_get_name(entry), color);
    file_stats_destroy(&target_stats);
}

void render_colors_print_name_with_target(const t_parsed_arguments *parsed_arguments, const t_file_entry *entry)
{
    if (entry == NULL)
        return;

    const char *name = file_entry_get_name(entry);
    const char *target = file_entry_get_link_target(entry);
    if (!parsed_arguments_should_color_files(parsed_arguments))
    {
        ft_printf("%s", name);
        if (target != NULL)
            ft_printf(" -> %s", target);
        return;
    }

    t_file_stats *target_stats = NULL;
    const char *entry_color = get_entry_color(entry, &target_stats);
    print_colored_text(name, entry_color);
    if (target != NULL)
    {
        ft_printf(" -> ");
        const char *target_color = target_stats == NULL
            ? COLOR_ORPHAN
            : get_stats_color(target, target_stats);
        print_colored_text(target, target_color);
    }
    file_stats_destroy(&target_stats);
}
