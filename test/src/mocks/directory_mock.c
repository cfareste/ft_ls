#include <dirent.h>
#include <errno.h>
#include <stdlib.h>
#include "libft.h"
#include "mocks.h"
#include "path_builder.h"

typedef struct s_mock_dir
{
    const t_vfs_mock_entry *dir_entry;
    struct dirent entry;
    unsigned int next_index;
    int error_on_close;
    char *opened_path;
} t_mock_dir;

static unsigned char get_entry_dtype(const char *directory_path, const char *name)
{
    if (ft_are_string_equals(name, ".") || ft_are_string_equals(name, ".."))
        return DT_DIR;

    char *path = build_path(directory_path, name);
    const t_vfs_mock_entry *entry = find_vfs_entry(path);
    free(path);

    if (entry == NULL || entry->unknown_directory_type || entry->errors.lstat_errno != 0)
        return DT_UNKNOWN;
    return IFTODT(entry->stats.st_mode);
}

DIR *mock_opendir(const char *path)
{
    trace_call("opendir", path);
    const t_vfs_mock_entry *dir_entry = find_vfs_entry(path);

    if (dir_entry == NULL)
    {
        errno = ENOENT;
        return NULL;
    }

    if (dir_entry->errors.opendir_errno != 0)
    {
        errno = dir_entry->errors.opendir_errno;
        return NULL;
    }

    while (S_ISLNK(dir_entry->stats.st_mode))
    {
        dir_entry = find_vfs_entry(dir_entry->target);
        if (dir_entry == NULL)
            return NULL;
    }

    if (!S_ISDIR(dir_entry->stats.st_mode))
        return NULL;

    t_mock_dir *dir = ft_safe_calloc(1, sizeof(t_mock_dir));
    dir->dir_entry = dir_entry;
    dir->opened_path = ft_safe_strdup(path);
    dir->next_index = 0;
    dir->error_on_close = dir_entry->errors.closedir_errno;
    return (DIR *) dir;
}

struct dirent *mock_readdir(DIR *dirp)
{
    t_mock_dir *stream = (t_mock_dir *)dirp;
    trace_call("readdir", stream ? stream->opened_path : NULL);

    if (stream == NULL || stream->dir_entry == NULL || stream->dir_entry->entries == NULL)
        return NULL;

    if (stream->dir_entry->errors.readdir_errno != 0 && stream->dir_entry->errors.entry_idx == stream->next_index)
    {
        errno = stream->dir_entry->errors.readdir_errno;
        return NULL;
    }

    const char *next_entry_name = stream->dir_entry->entries[stream->next_index];
    if (next_entry_name == NULL)
        return NULL;

    ft_bzero(&stream->entry, sizeof(struct dirent));
    ft_strlcpy(stream->entry.d_name, next_entry_name, sizeof(stream->entry.d_name));
    stream->entry.d_type = get_entry_dtype(stream->dir_entry->path, next_entry_name);
    stream->next_index++;

    return &stream->entry;
}

int mock_closedir(DIR *dirp)
{
    int result = 0;
    const t_mock_dir *stream = (t_mock_dir *)dirp;
    trace_call("closedir", stream ? stream->opened_path : NULL);

    if (stream != NULL && stream->error_on_close != 0) {
        errno = stream->error_on_close;
        result = -1;
    }

    if (stream != NULL)
        free(stream->opened_path);
    free(dirp);
    return result;
}
