#include "../libarg.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static void	arg_bzero(char *buffer, size_t n)
{
	size_t	i;

	i = 0;
	while (i < n)
	{
		buffer[i] = 0;
		i++;
	}
}

void	arg_free(t_arg_parser *parser)
{
	size_t	i;
	size_t	j;

	if (!parser)
		return;
	i = 0;
	while (parser->items && i < parser->spec_count)
	{
		if (parser->items[i].spec
			&& parser->items[i].spec->type == ARG_STRING_LIST
			&& parser->items[i].spec->flags == ARG_MULTIPLE)
		{
			j = 0;
			while (j < parser->items[i].count)
			{
				free((void *)parser->items[i].list[j]);
				j++;
			}
			free((void *)parser->items[i].list);
		}
		i++;
	}
	free(parser->items);
	free((void *)parser->positionals);
	free((void *)parser->resolved_positionals);
	arg_bzero((char *)parser, sizeof(*parser));
}
