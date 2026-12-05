#include "libft.h"

size_t	ft_ceil_div(const size_t value, const size_t divisor)
{
	return (value / divisor + (value % divisor != 0));
}
