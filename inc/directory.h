#pragma once

#include "file_stats.h"

typedef struct s_dir_stream t_dir_stream;
typedef struct s_dir_entry t_dir_entry;

t_dir_stream *directory_open(const char *path);
/* The entry is borrowed until the next read or close of the stream. */
const t_dir_entry *directory_get_next_entry(t_dir_stream *dir_stream);
const char *directory_get_entry_name(const t_dir_entry *dir_entry);
t_file_type directory_get_entry_type(const t_dir_entry *dir_entry);
int directory_is_entry_empty(const t_dir_entry *dir_entry);
int directory_is_entry_hidden_file(const t_dir_entry *dir_entry);
int directory_close(t_dir_stream **dir_stream);
