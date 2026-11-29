/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   print_simple_utils_bonus.c                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: cfidalgo <cfidalgo@student.42barcel>       +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2024/02/13 13:06:57 by cfidalgo          #+#    #+#             */
/*   Updated: 2024/02/17 01:40:57 by cfidalgo         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "libft.h"
#include <limits.h>

static char *format_unsigned_decimal(char *end, unsigned long number)
{
    *--end = '\0';
    do
    {
        *--end = '0' + number % 10;
        number /= 10;
    } while (number != 0);
    return end;
}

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

static int	print_sig_number_string(char *num_str, t_ft_printf_flags *flags, long n)
{
	int	byt_wri;
	int	wdt_wri;

	if (flags->minus)
	{
		if (check_for_signs_flags(n, flags) == -1)
			return (-1);
		byt_wri = print_precised_number(num_str, flags, n);
		if (byt_wri == -1)
			return (-1);
		wdt_wri = print_width(flags->fd, calc_total_width(num_str, flags, byt_wri), ' ');
		if (wdt_wri == -1)
			return (-1);
		return (byt_wri + wdt_wri);
	}
	wdt_wri = 0;
	if ((!flags->zero && flags->width)
		|| (flags->zero && flags->precision != -2 && flags->width))
		wdt_wri = print_width(flags->fd, calc_total_width(num_str, flags, 0), ' ');
	if (wdt_wri == -1 || check_for_signs_flags(n, flags) == -1)
		return (-1);
	byt_wri = print_precised_number(num_str, flags, n);
	if (byt_wri == -1)
		return (-1);
	return (byt_wri + wdt_wri);
}

static int	print_uns_nbr_string(char *num_str, t_ft_printf_flags *flags, unsigned long n)
{
	int	byt_wri;
	int	wdt_wri;

	if (flags->minus)
	{
		byt_wri = print_precised_number(num_str, flags, n);
		if (byt_wri == -1)
			return (-1);
		wdt_wri = print_width(flags->fd, calc_total_width(num_str, flags, byt_wri), ' ');
		if (wdt_wri == -1)
			return (-1);
		return (byt_wri + wdt_wri);
	}
	wdt_wri = 0;
	if ((!flags->zero && flags->width)
		|| (flags->zero && flags->precision != -2 && flags->width))
		wdt_wri = print_width(flags->fd, calc_total_width(num_str, flags, 0), ' ');
	if (wdt_wri == -1)
		return (-1);
	byt_wri = print_precised_number(num_str, flags, n);
	if (byt_wri == -1)
		return (-1);
	return (byt_wri + wdt_wri);
}

int print_number(long number, t_ft_printf_flags *flags)
{
    char buffer[sizeof(unsigned long) * CHAR_BIT + 2];
    const unsigned long magnitude = number < 0
        ? 0UL - (unsigned long)number
        : (unsigned long)number;
    char *digits = format_unsigned_decimal(buffer + sizeof(buffer), magnitude);

    if (number < 0)
        *--digits = '-';
    return print_sig_number_string(digits, flags, number);
}

int print_unsigned_number(unsigned long number, t_ft_printf_flags *flags)
{
    char buffer[sizeof(unsigned long) * CHAR_BIT + 1];
    char *digits = format_unsigned_decimal(buffer + sizeof(buffer), number);

    return print_uns_nbr_string(digits, flags, number);
}
