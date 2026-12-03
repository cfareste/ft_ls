/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_itoa.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/01/15 13:32:46 by cfidalgo          #+#    #+#             */
/*   Updated: 2024/01/18 19:27:44 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <errno.h>
#include <stdlib.h>
#include "libft.h"

char	*ft_itoa(int n)
{
	unsigned long	magnitude;
	size_t			length;
	char			*text;

	magnitude = (unsigned long)n;
	if (n < 0)
		magnitude = 0UL - magnitude;
	length = ft_count_digits(magnitude) + (n < 0);
	text = malloc(length + 1);
	if (!text)
		return (NULL);
	ft_write_digits(text + length, magnitude);
	if (n < 0)
		text[0] = '-';
	return (text);
}

char	*ft_safe_itoa(int n)
{
	char	*num;

	num = ft_itoa(n);
	if (!num)
		exit(ENOMEM);
	return (num);
}
