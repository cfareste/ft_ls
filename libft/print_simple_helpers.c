/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_simple_helpers_bonus.c                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/02/06 19:40:52 by cfidalgo          #+#    #+#             */
/*   Updated: 2024/02/17 01:50:45 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdlib.h>
#include "libft.h"

char	*ft_write_digits(char *end, unsigned long number)
{
	*end = '\0';
	while (number >= 10)
	{
		end--;
		*end = '0' + number % 10;
		number /= 10;
	}
	end--;
	*end = '0' + number;
	return (end);
}

char	*ft_uitoa(unsigned long number)
{
	const size_t	length = ft_count_digits(number);
	char			*digits;

	digits = malloc(length + 1);
	if (!digits)
		return (NULL);
	ft_write_digits(digits + length, number);
	return (digits);
}
