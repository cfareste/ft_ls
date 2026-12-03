#include <grp.h>
#include <pwd.h>
#include <stdint.h>
#include <stdlib.h>
#include "identity.h"
#include "libft.h"

#define IDENTITY_BUCKET_COUNT 256

typedef struct s_cached_identity
{
    uintmax_t id;
    char *name;
    struct s_cached_identity *next;
} t_cached_identity;

static t_cached_identity *author_cache[IDENTITY_BUCKET_COUNT];
static t_cached_identity *group_cache[IDENTITY_BUCKET_COUNT];

static const char *lookup_author_name(const uintmax_t id)
{
    const struct passwd *author = getpwuid((uid_t)id);

    if (author == NULL)
        return NULL;

    return author->pw_name;
}

static const char *lookup_group_name(const uintmax_t id)
{
    const struct group *group = getgrgid((gid_t)id);

    if (group == NULL)
        return NULL;

    return group->gr_name;
}

static const char *get_cached_identity(t_cached_identity **cache, const uintmax_t id, const char *(*lookup_name)(uintmax_t))
{
    t_cached_identity **bucket = &cache[id % IDENTITY_BUCKET_COUNT];

    for (const t_cached_identity *entry = *bucket; entry != NULL; entry = entry->next)
    {
        if (entry->id == id)
            return entry->name;
    }

    t_cached_identity *entry = ft_safe_calloc(1, sizeof(*entry));

    const char *name = lookup_name(id);
    entry->id = id;
    entry->name = name == NULL ? ft_safe_itoa((int)id) : ft_safe_strdup(name);
    entry->next = *bucket;
    *bucket = entry;

    return entry->name;
}

static void clear_identity_cache(t_cached_identity **cache)
{
    for (size_t i = 0; i < IDENTITY_BUCKET_COUNT; i++)
    {
        while (cache[i] != NULL)
        {
            t_cached_identity *entry = cache[i];
            cache[i] = entry->next;
            free(entry->name);
            free(entry);
        }
    }
}

const char *identity_get_author(const uid_t id)
{
    return get_cached_identity(author_cache, id, lookup_author_name);
}

const char *identity_get_group(const gid_t id)
{
    return get_cached_identity(group_cache, id, lookup_group_name);
}

void identity_clear(void)
{
    clear_identity_cache(author_cache);
    clear_identity_cache(group_cache);
}
