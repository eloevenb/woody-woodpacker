/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_strtoul.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/11/08 11:18:22 by eloevenb          #+#    #+#             */
/*   Updated: 2022/11/18 17:43:03 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft.h"

unsigned long	ft_strtoul(const char *s, char **endptr, int base)
{
	unsigned long	n;
	int				digit;

	if (!s)
		return (0);
	n = 0;
	if (base == 0)
	{
		if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
		{
			base = 16;
			s += 2;
		}
		else
			base = 10;
	}
	while ((*s >= '0' && *s <= '9') ||
		(base == 16 && ((*s >= 'a' && *s <= 'f') || (*s >= 'A' && *s <= 'F'))))
	{
		if (*s >= '0' && *s <= '9')
			digit = *s - '0';
		else if (*s >= 'a' && *s <= 'f')
			digit = *s - 'a' + 10;
		else
			digit = *s - 'A' + 10;
		n = n * base + digit;
		s++;
	}
	if (endptr)
		*endptr = (char *)s;
	return (n);
}
