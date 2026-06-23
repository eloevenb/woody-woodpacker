#include "../include/libft.h"

typedef struct block {
	size_t		size;
	struct block	*next;
	int		free;
} block_t;

#define BLOCK_SIZE sizeof(block_t)

static block_t	*free_list = NULL;
static void	*heap_start = NULL;
static size_t	heap_size = 0;

void	heap_init(void *start, size_t size)
{
	heap_start = start;
	heap_size = size;
	free_list = (block_t *)start;
	free_list->size = size - BLOCK_SIZE;
	free_list->next = NULL;
	free_list->free = 1;
}

static void	split_block(block_t *b, size_t size)
{
	block_t	*new_block;

	if (b->size > size + BLOCK_SIZE + 8)
	{
		new_block = (block_t *)((char *)b + BLOCK_SIZE + size);
		new_block->size = b->size - size - BLOCK_SIZE;
		new_block->next = b->next;
		new_block->free = 1;
		b->size = size;
		b->next = new_block;
	}
}

void	*ft_malloc(size_t size)
{
	block_t	*b;

	if (size == 0)
		return (NULL);
	size = (size + 7) & ~7;
	b = free_list;
	while (b)
	{
		if (b->free && b->size >= size)
		{
			split_block(b, size);
			b->free = 0;
			return ((char *)b + BLOCK_SIZE);
		}
		b = b->next;
	}
	return (NULL);
}

void	ft_free(void *ptr)
{
	block_t	*b;

	if (!ptr)
		return;
	b = (block_t *)((char *)ptr - BLOCK_SIZE);
	b->free = 1;
	if (b->next && b->next->free)
	{
		b->size += BLOCK_SIZE + b->next->size;
		b->next = b->next->next;
	}
}

void	*ft_realloc(void *ptr, size_t size)
{
	block_t	*b;
	void	*new_ptr;
	size_t	copy_size;

	if (!ptr)
		return (ft_malloc(size));
	if (size == 0)
	{
		ft_free(ptr);
		return (NULL);
	}
	new_ptr = ft_malloc(size);
	if (new_ptr)
	{
		b = (block_t *)((char *)ptr - BLOCK_SIZE);
		if (b->size < size)
			copy_size = b->size;
		else
			copy_size = size;
		ft_memcpy(new_ptr, ptr, copy_size);
		ft_free(ptr);
	}
	return (new_ptr);
}
