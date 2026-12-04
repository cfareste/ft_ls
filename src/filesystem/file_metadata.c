#include <stddef.h>
#include "file_metadata.h"

int file_metadata_is_valid(const t_file_metadata *metadata)
{
    return metadata != NULL && metadata->type != FILE_TYPE_UNKNOWN;
}
