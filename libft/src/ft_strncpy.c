/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_strncpy.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/11/08 11:18:22 by eloevenb          #+#    #+#             */
/*   Updated: 2022/11/18 17:43:03 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft.h"

char	*ft_strncpy(char *dest, const char *src, size_t n)
{
	char	*d;

	if (!dest || !src)
		return (NULL);
	d = dest;
	while (n && (*d++ = *src++))
		n--;
	while (n--)
		*d++ = '\0';
	return (dest);
}
