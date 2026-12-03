#pragma once

#include <sys/types.h>

const char *identity_get_author(uid_t id);
const char *identity_get_group(gid_t id);
void identity_clear(void);
