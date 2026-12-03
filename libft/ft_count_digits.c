#include "libft.h"

size_t	ft_count_digits(unsigned long number)
{
	size_t	digits;

	digits = 1;
	while (number >= 10)
	{
		number /= 10;
		digits++;
	}
	return (digits);
}
