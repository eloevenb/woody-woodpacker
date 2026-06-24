/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_strtod.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+#+   +#+           */
/*   Created: 2025/01/01 00:00:00 by eloevenb          #+#    #+#             */
/*   Updated: 2025/01/01 00:00:00 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft_freestanding.h"

static int	ft_isdigit_local(int c)
{
	return (c >= '0' && c <= '9');
}

static int	ft_isspace_local(int c)
{
	return (c == ' ' || c == '\t' || c == '\n' || c == '\r'
		|| c == '\v' || c == '\f');
}

double	ft_strtod(const char *nptr, char **endptr)
{
	const char	*p;
	double		result;
	double		fraction;
	double		divisor;
	int		sign;
	int		exp_sign;
	int		exponent;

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
	result = 0.0;
	while (ft_isdigit_local(*p))
	{
		result = result * 10.0 + (*p - '0');
		p++;
	}
	if (*p == '.')
	{
		p++;
		fraction = 0.0;
		divisor = 1.0;
		while (ft_isdigit_local(*p))
		{
			fraction = fraction * 10.0 + (*p - '0');
			divisor *= 10.0;
			p++;
		}
		result += fraction / divisor;
	}
	if (*p == 'e' || *p == 'E')
	{
		p++;
		exp_sign = 1;
		if (*p == '-')
		{
			exp_sign = -1;
			p++;
		}
		else if (*p == '+')
			p++;
		exponent = 0;
		while (ft_isdigit_local(*p))
		{
			exponent = exponent * 10 + (*p - '0');
			p++;
		}
		while (exponent > 0)
		{
			if (exp_sign > 0)
				result *= 10.0;
			else
				result /= 10.0;
			exponent--;
		}
	}
	if (endptr)
		*endptr = (char *)p;
	return (sign * result);
}
