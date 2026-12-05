/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   handle_flags_helpers_bonus.c                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/02/12 18:04:18 by cfidalgo          #+#    #+#             */
/*   Updated: 2024/02/17 00:27:51 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"

static void	set_flag(char flag, t_ft_printf_flags *flags)
{
	if (flag == '-')
		flags->minus = 1;
	else if (flag == '+')
		flags->plus = 1;
	else if (flag == ' ')
		flags->space = 1;
	else if (flag == '#')
		flags->hashtag = 1;
	else if (flag == '0')
		flags->zero = 1;
}

static int	get_number(char const *str, int *pos)
{
	int	number;

	number = 0;
	while (ft_isdigit(str[*pos]))
	{
		number = number * 10 + (str[*pos] - '0');
		(*pos)++;
	}
	return (number);
}

int	count_flags(char const *str, int *pos, t_ft_printf_flags *flags)
{
	while (str[*pos] == '-' || str[*pos] == '+' || str[*pos] == ' '
		|| str[*pos] == '#' || str[*pos] == '0')
	{
		set_flag(str[*pos], flags);
		*pos = *pos + 1;
	}
	if (ft_isdigit(str[*pos]))
		flags->width = get_number(str, pos);
	if (str[*pos] == '.')
	{
		*pos = *pos + 1;
		flags->precision = get_number(str, pos);
	}
	if (flags->width == -1 || flags->precision == -1)
		return (-1);
	return (0);
}

void	reset_flags(t_ft_printf_flags *flags)
{
	flags->minus = 0;
	flags->plus = 0;
	flags->space = 0;
	flags->hashtag = 0;
	flags->zero = 0;
	flags->width = 0;
	flags->precision = FT_PRECISION_UNSET;
}
