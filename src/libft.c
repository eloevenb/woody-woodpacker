#include "libft.h"

void	ft_bzero(void *s, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n)
	{
		((char *) s)[(int) i] = '\0';
		i++;
	}
}

void	*ft_calloc(size_t nmemb, size_t size)
{
	void	*mem;
	size_t	i;

	if (nmemb == 0 || size == 0)
		return (malloc(0));
	if ((int) nmemb > INT_MAX / (int) size)
		return (NULL);
	mem = malloc(nmemb * size);
	if (!mem)
		return (NULL);
	i = 0;
	while (i / size < nmemb)
	{
		((char *) mem)[(int) i] = '\0';
		i++;
	}
	return (mem);
}

int	ft_memcmp(const void *s1, const void *s2, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n && ((unsigned char *) s2)[i] == ((unsigned char *) s1)[i])
		i++;
	if (i < n)
		return (((unsigned char *) s1)[i] - ((unsigned char *) s2)[i]);
	return (0);
}

void	*ft_memcpy(void *dest, const void *src, size_t n)
{
	size_t		i;
	char		*dest_ptr;
	const char	*src_ptr;

	dest_ptr = (char *) dest;
	src_ptr = (const char *) src;
	i = 0;
	if (dest_ptr != src_ptr)
	{
		while (i < n)
		{
			dest_ptr[i] = src_ptr[i];
			i++;
		}
	}
	return (dest);
}

void	*ft_memmove(void *dest, const void *src, size_t n)
{
	size_t		i;
	char		*dest_ptr;
	const char	*src_ptr;

	dest_ptr = (char *) dest;
	src_ptr = (const char *) src;
	i = 0;
	if (!dest && !src)
		return (NULL);
	while (i < n)
	{
		if (dest_ptr < src_ptr)
			dest_ptr[i] = src_ptr[i];
		else
			dest_ptr[n - i - 1] = src_ptr[n - i - 1];
		i++;
	}
	return (dest);
}


void	*ft_memset(void *s, int c, size_t n)
{
	size_t	i;
	char	*s_ptr;

	s_ptr = (char *) s;
	i = 0;
	while (i < n)
	{
		s_ptr[i] = c;
		i++;
	}
	return (s);
}

size_t	ft_strlen(const char *s)
{
	size_t	len;

	len = 0;
	while (s[len])
		len++;
	return (len);
}