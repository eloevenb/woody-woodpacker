#include "ft_arg_internal.h"

#include <stdlib.h>
#include <string.h>
#include "libft_freestanding.h"

static int	parse_default_value(t_arg_item *item)
{
	char	*endptr;

	if (!item->spec->default_str)
		return (0);
	if (item->spec->type == ARG_BOOL)
	{
		if (ft_strcmp(item->spec->default_str, "1") == 0
			|| ft_strcmp(item->spec->default_str, "true") == 0)
			item->value.b = 1;
		return (0);
	}
	if (item->spec->type == ARG_INT)
	{
		item->value.i = ft_strtol(item->spec->default_str, &endptr, 10);
		return (*endptr != '\0');
	}
	if (item->spec->type == ARG_FLOAT)
	{
		item->value.f = ft_strtod(item->spec->default_str, &endptr);
		return (*endptr != '\0');
	}
	if (item->spec->type == ARG_STRING)
		item->value.s = item->spec->default_str;
	return (0);
}

int	arg_init(t_arg_parser *parser, const t_arg_spec *specs, size_t spec_count)
{
	size_t	i;

	if (!parser || !specs || spec_count == 0)
		return (1);
	ft_memset(parser, 0, sizeof(*parser));
	parser->specs = specs;
	parser->spec_count = spec_count;
	parser->items = ft_calloc(spec_count, sizeof(t_arg_item));
	if (!parser->items)
		return (1);
	i = 0;
	while (i < spec_count)
	{
		parser->items[i].spec = &specs[i];
		if (parse_default_value(&parser->items[i]) != 0)
		{
			parser->error_msg = "Invalid default value";
			parser->error_spec = &specs[i];
			return (1);
		}
		i++;
	}
	return (0);
}

int	arg_set_positional_specs(t_arg_parser *parser,
		const t_positional_spec *specs, size_t spec_count,
		const char *positionals_help)
{
	size_t	i;
	int		seen_optional;
	int		trailing_required_started;

	if (!parser || (!specs && spec_count > 0))
		return (1);
	i = 0;
	seen_optional = 0;
	trailing_required_started = 0;
	while (i < spec_count)
	{
		if ((specs[i].flags & ARG_MULTIPLE) && i + 1 < spec_count)
			return (1);
		if (!(specs[i].flags & ARG_REQUIRED))
			seen_optional = 1;
		else if (seen_optional)
			trailing_required_started = 1;
		if (trailing_required_started && !(specs[i].flags & ARG_REQUIRED))
			return (1);
		i++;
	}
	parser->positional_specs = specs;
	parser->positional_spec_count = spec_count;
	parser->positionals_help = positionals_help;
	return (0);
}

void	arg_set_help_footer(t_arg_parser *parser, const char *footer)
{
	if (!parser)
		return ;
	parser->help_footer = footer;
}
