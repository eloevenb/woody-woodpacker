/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ft_printf.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2022/11/18 23:14:53 by eloevenb          #+#    #+#             */
/*   Updated: 2023/02/28 21:35:25 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "../libft.h"

static size_t	append_substring(const char *format, t_list **strings)
{
	char	*end;
	size_t	size;
	t_list	*new;

	end = ft_strchr(format, '%');
	if (!end)
		size = ft_strlen(format);
	else
		size = (size_t) (end - format) - 1;
	new = ft_lstnew(ft_substr(format, 0, size));
	if (!new)
		return (0);
	ft_lstadd_back(strings, new);
	return (size);
}

static char	*alloc_char(char c)
{
	char	*str;

	str = malloc(2 * sizeof(char));
	if (!str)
		return (NULL);
	str[0] = c;
	str[1] = '\0';
	return (str);
}

static size_t	ft_convert(va_list *args, const char *format, t_list **strings)
{
	if (format[1] == '%')
		ft_lstadd_back(strings, ft_lstnew(alloc_char('%')));
	else if (format[1] == 'c')
		ft_lstadd_back(strings, ft_lstnew(alloc_char(va_arg(*args, int))));
	else if (format[1] == 's')
		ft_lstadd_back(strings, ft_lstnew(ft_strdup(va_arg(*args, char *))));
	else if (format[1] == 'i' || format[1] == 'd')
		ft_lstadd_back(strings, ft_lstnew(ft_itoa(va_arg(*args, int))));
	else if (format[1] == 'u')
		ft_lstadd_back(strings, ft_lstnew(ft_utoa(va_arg(*args, unsigned int))));
	else
		return (1);
	return (2);
}

int	size_sum(t_list *strings)
{
	if (!strings)
		return (0);
	return ((int) ft_strlen((char *) strings->content) + size_sum(strings->next));
}

static void	fill_cat(t_list *strings, char *cat)
{
	int		i;
	int		j;
	t_list	*iter;

	i = 0;
	iter = strings;
	while (iter)
	{
		j = 0;
		while (((char *) iter->content)[j])
		{
			cat[i] = ((char *) iter->content)[j];
			j++;
			i++;
		}
		iter = iter->next;
	}
	cat[i] = '\0';
}

int	ft_fprintf(int fd, const char *format, ...)
{
	va_list		args;
	t_list		*strings;
	char		*cat;
	int			i;

	if (!format)
		return (-1);
	va_start(args, format);
	i = 0;
	strings = NULL;
	while (format[i])
	{
		if (format[i] != '%')
			i += append_substring(format + i, &strings);
		else
			i += ft_convert(&args, format, &strings);
	}
	i = size_sum(strings);
	cat = (char *) malloc((i + 1) * sizeof(char));
	if (cat)
	{
		fill_cat(strings, cat);
		ft_putstr_fd(cat, fd);
		free(cat);
	}
	ft_lstclear(&strings, &free);
	return (i);
}

int	ft_printf(const char *format, ...)
{
	va_list		args;
	t_list		*strings;
	char		*cat;
	int			i;

	if (!format)
		return (-1);
	va_start(args, format);
	i = 0;
	strings = NULL;
	while (format[i])
	{
		if (format[i] != '%')
			i += append_substring(format + i, &strings);
		else
			i += ft_convert(&args, format, &strings);
	}
	i = size_sum(strings);
	cat = (char *) malloc((i + 1) * sizeof(char));
	if (cat)
	{
		fill_cat(strings, cat);
		ft_putstr_fd(cat, STDOUT_FILENO);
		free(cat);
	}
	ft_lstclear(&strings, &free);
	return (i);
}