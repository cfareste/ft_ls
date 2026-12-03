#include <stdint.h>
#include <stdlib.h>
#include "path_builder.h"
#include "libft.h"

#define CURRENT_DIRECTORY "."

char *build_full_path_with_lengths(const char *directory_path, const size_t directory_length, const char *child_path, const size_t child_length)
{
    if (directory_path == NULL || directory_length == 0 || child_path == NULL)
        return NULL;

    const size_t needs_slash = directory_path[directory_length - 1] != '/';
    const size_t child_offset = directory_length + needs_slash;
    char *path = ft_safe_calloc(child_offset + child_length + 1, sizeof(char));

    ft_memcpy(path, directory_path, directory_length);
    if (needs_slash)
        path[directory_length] = '/';
    ft_memcpy(path + child_offset, child_path, child_length);

    return path;
}

char *build_full_path(const char *directory_path, const char *child_path)
{
    if (!ft_is_valid_path(directory_path) || !ft_is_valid_path(child_path))
        return NULL;

    return build_full_path_with_lengths(directory_path, ft_strlen(directory_path), child_path, ft_strlen(child_path));
}

char *build_path(const char *directory_path, const char *child_path)
{
    if (!ft_is_valid_path(directory_path) || !ft_is_valid_path(child_path))
        return NULL;

    if (ft_are_string_equals(directory_path, CURRENT_DIRECTORY))
        return ft_safe_strdup(child_path);

    return build_full_path(directory_path, child_path);
}
