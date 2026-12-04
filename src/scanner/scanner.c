#include <stdlib.h>
#include "parsed_arguments.h"
#include "scanner.h"
#include "file_entry_array.h"
#include "directory.h"
#include "libft.h"
#include "path_builder.h"

struct s_scanner_context
{
    t_metadata_level metadata_level;
    int sort_by_time;
    int recurse;
    int color_files;
    int filter_hidden_files;
};

typedef struct s_scan_state
{
    const t_scanner_context *context;
    const char *directory_path;
    size_t directory_path_length;
    int is_current_directory;
    t_dir_stream *directory_stream;
    char *failed_entry_path;
    int directory_operation_failed;
} t_scan_state;

static void record_failed_entry(t_scan_state *state, const char *entry_path)
{
    free(state->failed_entry_path);
    state->failed_entry_path = ft_safe_strdup(entry_path);
}

static int should_skip_entry(const t_scan_state *state, const t_dir_entry *entry)
{
    return state->context->filter_hidden_files && directory_is_entry_hidden_file(entry);
}

static t_file_stats *retrieve_entry_stats(t_scan_state *state, const char *path)
{
    t_file_stats *stats = file_stats_retrieve(path, KEEP_SYMLINK, state->context->metadata_level);

    if (stats == NULL || file_stats_target_retrieval_failed(stats))
    {
        file_stats_report_target_error(stats, path);
        record_failed_entry(state, path);
    }

    return stats;
}

static int should_retrieve_entry_stats(const t_scanner_context *context, const t_file_type type)
{
    return context->metadata_level != METADATA_BASIC
            || context->sort_by_time
            || (type == FILE_TYPE_UNKNOWN && (context->recurse || context->color_files))
            || (context->color_files && (type == FILE_TYPE_REGULAR || type == FILE_TYPE_DIRECTORY));
}

static int needs_link_lookup(const t_scanner_context *context, const t_file_type type)
{
    return context->color_files && type == FILE_TYPE_SYMLINK;
}

static char *build_entry_path_if_needed(const t_scan_state *state, const char *name,
    const t_file_type type, const int needs_stats)
{
    if (state->is_current_directory)
        return NULL;
    if (!needs_stats && !needs_link_lookup(state->context, type))
        return NULL;

    return build_full_path_with_lengths(state->directory_path, state->directory_path_length, name, ft_strlen(name));
}

static t_file_entry *create_entry_from_stats(t_scan_state *state, const char *name, const char *full_path)
{
    const char *path = full_path;
    if (path == NULL)
        path = name;

    t_file_stats *stats = retrieve_entry_stats(state, path);
    const char *link_path = NULL;
    if (needs_link_lookup(state->context, file_stats_get_type(stats)))
        link_path = full_path;

    t_file_entry *entry = file_entry_create(name, link_path, file_stats_get_metadata(stats));
    file_stats_destroy(&stats);
    return entry;
}

static t_file_entry *create_entry_from_directory_type(const char *name, const char *link_path, const t_file_type type)
{
    const t_file_metadata metadata = {
        .type = type
    };

    return file_entry_create(name, link_path, &metadata);
}

static t_file_entry *create_entry(t_scan_state *state, const char *name, const t_file_type type)
{
    const int needs_stats = should_retrieve_entry_stats(state->context, type);
    char *full_path = build_entry_path_if_needed(state, name, type, needs_stats);
    t_file_entry *entry;

    if (needs_stats)
        entry = create_entry_from_stats(state, name, full_path);
    else
        entry = create_entry_from_directory_type(name, full_path, type);

    free(full_path);
    return entry;
}

static void append_entry(t_scan_state *state, const t_dir_entry *directory_entry, t_file_entry_array *entries)
{
    if (should_skip_entry(state, directory_entry))
        return;

    const char *name = directory_get_entry_name(directory_entry);
    const t_file_type type = directory_get_entry_type(directory_entry);
    file_entry_array_push(entries, create_entry(state, name, type));
}

static void scan_directory_entries(t_scan_state *state, t_file_entry_array *entries)
{
    const t_dir_entry *entry = directory_get_next_entry(state->directory_stream);

    while (!directory_is_entry_empty(entry))
    {
        append_entry(state, entry, entries);
        entry = directory_get_next_entry(state->directory_stream);
    }

    state->directory_operation_failed = entry == NULL;
}

static t_result *create_scan_result(const t_scan_state *state, t_file_entry_array *entries)
{
    if (state->directory_operation_failed)
        return result_create_failed(entries, state->directory_path);
    if (state->failed_entry_path != NULL)
        return result_create_failed(entries, state->failed_entry_path);

    return result_create_successful(entries);
}

static t_scan_state create_scan_state(const t_scanner_context *context, const char *path)
{
    t_scan_state state = {
        .directory_stream = directory_open(path)
    };

    if (state.directory_stream == NULL)
        return state;

    state.context = context;
    state.directory_path = path;
    state.directory_path_length = ft_strlen(path);
    state.is_current_directory = ft_are_string_equals(path, CURRENT_DIRECTORY);
    return state;
}

t_scanner_context *scanner_context_create(const t_parsed_arguments *parsed_arguments)
{
    t_scanner_context *context = ft_safe_calloc(1, sizeof(t_scanner_context));

    context->metadata_level = parsed_arguments_get_metadata_level(parsed_arguments);
    context->sort_by_time = parsed_arguments_get_sort_type(parsed_arguments) == SORT_TIME;
    context->recurse = parsed_arguments_should_recurse(parsed_arguments);
    context->color_files = parsed_arguments_should_color_files(parsed_arguments);
    context->filter_hidden_files = parsed_arguments_should_filter_hidden_files(parsed_arguments);

    return context;
}

t_result *scan(const t_scanner_context *context, const char *path)
{
    if (context == NULL || !ft_is_valid_path(path))
        return result_create_failed(NULL, NULL);

    t_scan_state state = create_scan_state(context, path);
    if (state.directory_stream == NULL)
        return result_create_failed(NULL, path);

    t_file_entry_array *entries = file_entry_array_create();
    scan_directory_entries(&state, entries);
    if (directory_close(&state.directory_stream) == -1)
        state.directory_operation_failed = 1;

    t_result *result = create_scan_result(&state, entries);
    free(state.failed_entry_path);

    return result;
}

void scanner_context_destroy(t_scanner_context **context)
{
    if (context == NULL || *context == NULL)
        return;

    free(*context);
    *context = NULL;
}
