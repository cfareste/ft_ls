#include "libft.h"
#include "file_entry.h"
#include "file_stats.h"
#include "render_colors.h"
#include "parsed_arguments.h"

#define LINK_SEPARATOR " -> "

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
#define EXTENSION_COLOR(ext, code) { \
    .suffix = ext, \
    .length = sizeof(ext) - 1, \
    .color = code \
}

typedef struct s_extension_color
{
    const char *suffix;
    size_t length;
    const char *color;
} t_extension_color;

static const t_extension_color extensions[] = {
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

static const char *const colors[FILE_TYPE_COLOR_COUNT] = {
    [FILE_TYPE_NONE] = COLOR_NORMAL,
    [FILE_TYPE_UNKNOWN] = COLOR_NORMAL,
    [FILE_TYPE_CHARDEVICE] = COLOR_DEVICE,
    [FILE_TYPE_BLOCKDEVICE] = COLOR_DEVICE,
    [FILE_TYPE_FIFO] = COLOR_FIFO,
    [FILE_TYPE_SYMLINK] = COLOR_SYMLINK,
    [FILE_TYPE_SOCKET] = COLOR_SOCKET
};

static int has_permission(const t_permissions permissions, const t_permissions permission)
{
    return (permissions & permission) != 0;
}

static const char *get_extension_color(const char *name, const size_t name_length)
{
    for (size_t i = 0; i < EXTENSION_COLOR_COUNT; i++)
    {
        const t_extension_color *extension = &extensions[i];

        if (name_length < extension->length)
            continue;

        const char *name_suffix = name + name_length - extension->length;
        if (ft_are_string_equals(name_suffix, extension->suffix))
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

static const char *get_directory_color(const t_permissions permissions)
{
    const int sticky = has_permission(permissions, PERM_STICKY);

    if (has_permission(permissions, PERM_OTHER_WRITE))
        return sticky ? COLOR_STICKY_OTHER_WRITABLE : COLOR_OTHER_WRITABLE;

    return sticky ? COLOR_STICKY : COLOR_DIRECTORY;
}

static const char *get_file_color(const char *name, const size_t length, const t_file_metadata *metadata)
{
    if (metadata->type == FILE_TYPE_DIRECTORY)
        return get_directory_color(metadata->permissions);
    if (metadata->type == FILE_TYPE_REGULAR)
        return get_regular_file_color(name, length, metadata->permissions);
    if ((unsigned)metadata->type >= FILE_TYPE_COLOR_COUNT)
        return COLOR_NORMAL;

    return colors[metadata->type];
}

static void print_colored_text(const char *text, const char *color)
{
    if (ft_is_str_empty(color))
    {
        ft_printf("%s", text);
        return;
    }

    ft_printf("%s%s%s", color, text, COLOR_RESET);
}

static void print_link_target(const char *target, const t_file_stats *stats, const int use_color)
{
    const char *color = COLOR_NORMAL;

    if (use_color && stats == NULL)
        color = COLOR_ORPHAN;
    else if (use_color)
        color = get_file_color(target, ft_strlen(target), file_stats_get_metadata(stats));

    ft_printf(LINK_SEPARATOR);
    print_colored_text(target, color);
}

static void print_symlink(const t_file_entry *entry, const int use_color, const t_name_color_format format)
{
    t_file_stats *target_stats = NULL;
    const char *link_color = COLOR_NORMAL;

    if (use_color)
    {
        target_stats = file_stats_retrieve(file_entry_get_path(entry), FOLLOW_TARGET_SILENTLY, METADATA_BASIC);
        link_color = target_stats == NULL ? COLOR_ORPHAN : COLOR_SYMLINK;
    }
    print_colored_text(file_entry_get_name(entry), link_color);

    const char *target = file_entry_get_link_target(entry);
    if (format == NAME_WITH_LINK_TARGET && target != NULL)
        print_link_target(target, target_stats, use_color);

    file_stats_destroy(&target_stats);
}

void render_colors_print_name(const t_parsed_arguments *arguments, const t_file_entry *entry, const t_name_color_format format)
{
    if (entry == NULL)
        return;

    const int use_color = parsed_arguments_should_color_files(arguments);
    const t_file_metadata *metadata = file_entry_get_metadata(entry);
    if (metadata->type == FILE_TYPE_SYMLINK)
    {
        print_symlink(entry, use_color, format);
        return;
    }

    const char *name = file_entry_get_name(entry);
    const char *color = COLOR_NORMAL;
    if (use_color)
        color = get_file_color(name, file_entry_get_name_length(entry), metadata);
    print_colored_text(name, color);
}
