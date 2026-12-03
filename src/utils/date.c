#include <time.h>
#include "date.h"
#include "libft.h"

#define UNKNOWN_MONTH "?"

enum e_ctime_layout
{
    MONTH_OFFSET = 4,
    MONTH_LENGTH = 3,
    DAY_OFFSET = 8,
    HOUR_OFFSET = 11,
    MINUTE_OFFSET = 14,
    SECOND_OFFSET = 17,
    YEAR_OFFSET = 20,
    MONTH_COUNT = 12
};

static const char *const months[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

static int get_month_number(const char *month)
{
    for (int i = 0; i < MONTH_COUNT; i++)
    {
        if (ft_strncmp(month, months[i], MONTH_LENGTH) == EQUAL_STRINGS)
            return i + 1;
    }
    return 0;
}

t_date date_empty(void)
{
    return (t_date){0};
}

const char *date_get_month_abbreviation(const int month)
{
    if (month < 1 || month > MONTH_COUNT)
        return UNKNOWN_MONTH;
    return months[month - 1];
}

t_date date_from_time(const time_t timestamp)
{
    const char *str = ctime(&timestamp);

    if (str == NULL)
        return date_empty();

    return (t_date){
        .day = ft_atoi(&str[DAY_OFFSET]),
        .month = get_month_number(&str[MONTH_OFFSET]),
        .year = ft_atoi(&str[YEAR_OFFSET]),
        .hour = ft_atoi(&str[HOUR_OFFSET]),
        .minute = ft_atoi(&str[MINUTE_OFFSET]),
        .second = ft_atoi(&str[SECOND_OFFSET]),
        .nanoseconds = 0,
        .timestamp = timestamp
    };
}

int date_compare_newest_first(const t_date first, const t_date second)
{
    if (first.timestamp > second.timestamp)
        return -1;
    if (first.timestamp < second.timestamp)
        return 1;
    return (first.nanoseconds < second.nanoseconds) - (first.nanoseconds > second.nanoseconds);
}

time_t date_get_current_time(void)
{
    return time(NULL);
}
