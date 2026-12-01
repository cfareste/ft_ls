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

int	ft_clamp(const int value, const int min, const int max)
{
	if (value < min)
		return (min);
	if (value > max)
		return (max);
	return (value);
}
