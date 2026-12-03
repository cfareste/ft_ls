/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_simple_utils.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/02/13 13:06:57 by cfidalgo          #+#    #+#             */
/*   Updated: 2024/02/17 01:40:57 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include <limits.h>

#define DECIMAL_BUFFER_SIZE (sizeof(unsigned long) * CHAR_BIT + 2)

int	print_character(char c, t_ft_printf_flags *flags)
{
	int	byte_to_print;
	int	bytes_written;

	byte_to_print = ' ';
	if (flags->minus)
	{
		if (print_raw_char(flags->fd, c) == -1
			|| print_width(flags->fd, flags->width - 1, byte_to_print) == -1)
			return (-1);
	}
	else
	{
		if (flags->zero)
			byte_to_print = '0';
		if (print_width(flags->fd, flags->width - 1, byte_to_print) == -1
			|| print_raw_char(flags->fd, c) == -1)
			return (-1);
	}
	bytes_written = flags->width;
	if (!bytes_written)
		return (1);
	return (bytes_written);
}

static int	print_decimal(char *digits, unsigned long magnitude,
		char prefix, t_ft_printf_flags *flags)
{
	int	spaces;
	int	written;

	if (!flags->width && flags->precision == FT_PRECISION_UNSET
		&& !flags->plus && !flags->space)
		return (print_raw_string(flags->fd, digits));
	spaces = 0;
	if (!flags->minus && flags->width
		&& (!flags->zero || flags->precision != FT_PRECISION_UNSET))
	{
		spaces = print_width(flags->fd, calc_total_width(digits, flags, 0), ' ');
		if (spaces < 0)
			return (-1);
	}
	if (prefix && print_raw_char(flags->fd, prefix) < 0)
		return (-1);
	written = print_precised_number(digits, flags, magnitude);
	if (written < 0)
		return (-1);
	if (flags->minus)
		spaces = print_width(flags->fd, calc_total_width(digits, flags, written), ' ');
	if (spaces < 0)
		return (-1);
	return (spaces + written);
}

int	print_number(long number, t_ft_printf_flags *flags)
{
	char			buffer[DECIMAL_BUFFER_SIZE];
	char			*digits;
	unsigned long	magnitude;
	char			prefix;

	magnitude = (unsigned long)number;
	if (number < 0)
		magnitude = 0UL - magnitude;
	digits = ft_write_digits(buffer + DECIMAL_BUFFER_SIZE - 1, magnitude);
	prefix = 0;
	if (number < 0)
	{
		digits--;
		*digits = '-';
	}
	else if (flags->plus)
		prefix = '+';
	else if (flags->space)
		prefix = ' ';
	return (print_decimal(digits, magnitude, prefix, flags));
}

int	print_unsigned_number(unsigned long number, t_ft_printf_flags *flags)
{
	char	buffer[DECIMAL_BUFFER_SIZE];
	char	*digits;

	digits = ft_write_digits(buffer + DECIMAL_BUFFER_SIZE - 1, number);
	return (print_decimal(digits, number, 0, flags));
}
