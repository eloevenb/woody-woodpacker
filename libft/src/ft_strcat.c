/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_strcat.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/11/08 11:18:22 by eloevenb          #+#    #+#             */
/*   Updated: 2022/11/18 17:43:03 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft.h"

char	*ft_strcat(char *dest, const char *src)
{
	char	*d;

	if (!dest || !src)
		return (NULL);
	d = dest;
	while (*d)
		d++;
	while ((*d++ = *src++))
		;
	return (dest);
}
