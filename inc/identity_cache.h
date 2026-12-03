#pragma once

#include <sys/types.h>

const char *identity_cache_author(uid_t id);
const char *identity_cache_group(gid_t id);
void identity_cache_clear(void);
