#pragma once

#include <stddef.h>

#define CURRENT_DIRECTORY "."
#define PARENT_DIRECTORY ".."

char *build_full_path_with_lengths(const char *directory_path, size_t directory_length, const char *child_path, size_t child_length);
char *build_full_path(const char *directory_path, const char *child_path);
char *build_path(const char *directory_path, const char *child_path);
