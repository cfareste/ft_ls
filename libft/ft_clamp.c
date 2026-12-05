/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_clamp.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/01 20:07:18 by cfidalgo          #+#    #+#             */
/*   Updated: 2026/12/01 20:07:18 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"

int	ft_clamp(const int value, const int min, const int max)
{
	if (value < min)
		return (min);
	if (value > max)
		return (max);
	return (value);
}

size_t	ft_clamp_ul(const size_t value, const size_t min, const size_t max)
{
	return (ft_max(min, ft_min(value, max)));
}
