/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_strtol.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/01/01 00:00:00 by eloevenb          #+#    #+#             */
/*   Updated: 2025/01/01 00:00:00 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft_freestanding.h"

static int	ft_isspace_local(int c)
{
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r'
		|| c == '\v' || c == '\f');
}

static int	get_base_digit(char c, int base)
{
	int	val;

	if (c >= '0' && c <= '9')
		val = c - '0';
	else if (c >= 'a' && c <= 'z')
		val = c - 'a' + 10;
	else if (c >= 'A' && c <= 'Z')
		val = c - 'A' + 10;
	else
		return (-1);
	if (val >= base)
		return (-1);
	return (val);
}

long	ft_strtol(const char *nptr, char **endptr, int base)
{
	const char	*p;
	long		result;
	int		sign;
	int		digit;

	p = nptr;
	while (ft_isspace_local(*p))
		p++;
	sign = 1;
	if (*p == '-')
	{
		sign = -1;
		p++;
	}
	else if (*p == '+')
		p++;
	if ((base == 0 || base == 16) && *p == '0'
		&& (p[1] == 'x' || p[1] == 'X'))
	{
		base = 16;
		p += 2;
	}
	else if (base == 0)
	{
		if (*p == '0')
			base = 8;
		else
			base = 10;
	}
	result = 0;
	while ((digit = get_base_digit(*p, base)) >= 0)
	{
		result = result * base + digit;
		p++;
	}
	if (endptr)
		*endptr = (char *)p;
	return (sign * result);
}
