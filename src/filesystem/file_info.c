#include <stddef.h>
#include "file_info.h"

int file_info_is_valid(const t_file_info *info)
{
    return info != NULL && info->type != FILE_TYPE_UNKNOWN;
}
