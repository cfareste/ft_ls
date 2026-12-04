#undef time
#undef ctime

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "mocks.h"

static char trace[8192];
static size_t used;
static int recording;

void trace_start(void)
{
    recording = 1;
    used = 0;
    trace[0] = '\0';
}

void trace_call(const char *operation, const char *argument)
{
    if (!recording)
        return;
    int length = snprintf(trace + used, sizeof(trace) - used, "%s %s\n",
        operation, argument == NULL ? "" : argument);
    if (length < 0 || (size_t)length >= sizeof(trace) - used)
        abort();
    used += (size_t)length;
}

const char *trace_finish(void)
{
    recording = 0;
    return trace;
}

time_t time_mock(time_t *out)
{
    trace_call("time", NULL);
    const time_t now = vfs_mock_make_timestamp(1, 7, 2026, 12, 0, 0) + 180 * 24 * 60 * 60;
    if (out != NULL)
        *out = now;
    return now;
}

char *ctime_mock(const time_t *timestamp)
{
    trace_call("ctime", NULL);
    return ctime(timestamp);
}
