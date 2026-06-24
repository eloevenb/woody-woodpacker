/*
 * Format Utilities - Common format operations and detection
 *
 * This module provides utilities for format detection and handling that
 * work across all supported executable formats.
 */

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "format.h"
#include "libft.h"
#include "libft_freestanding.h"

int	format_is_supported(const uint8_t *data, size_t size)
{
	t_format_type	type;
	t_exec_info	info;

	type = format_detect(data, size);
	if (type == FORMAT_TYPE_UNKNOWN)
		return (0);
	if (format_parse(data, size, &info) < 0)
		return (0);
	format_free(&info);
	return (1);
}

const char	*format_get_supported_names(void)
{
	static char	names_buffer[256];
	static int	initialized = 0;
	size_t		offset;
	int		count;
	int		i;
	const t_format_ops	*ops;
	size_t		name_len;

	if (!initialized)
	{
		offset = 0;
		count = 0;
		i = 0;
		while (i < FORMAT_TYPE_COUNT && offset < sizeof(names_buffer) - 8)
		{
			ops = format_get_ops(i);
			if (ops && ops->name)
			{
				if (count > 0)
				{
					names_buffer[offset++] = ',';
					names_buffer[offset++] = ' ';
				}
                name_len = ft_strlen(ops->name);
				if (offset + name_len >= sizeof(names_buffer) - 1)
					name_len = sizeof(names_buffer) - offset - 1;
				ft_memcpy(names_buffer + offset, ops->name, name_len);
				offset += name_len;
				count++;
			}
			i++;
		}
		names_buffer[offset] = '\0';
		initialized = 1;
	}
	return (names_buffer);
}

int	format_validate_for_packing(const t_exec_info *info)
{
	if (!info)
	{
		fprintf(stderr, "Error: No executable info provided\n");
		return (-1);
	}
	if (info->format_type == FORMAT_TYPE_UNKNOWN)
	{
		fprintf(stderr, "Error: Unknown executable format\n");
		return (-1);
	}
	if (info->num_segments == 0)
	{
		fprintf(stderr, "Error: Executable has no loadable segments\n");
		return (-1);
	}
	if (info->entry_point == 0)
	{
		fprintf(stderr, "Error: Executable has no entry point\n");
		return (-1);
	}
	return (0);
}

int	format_get_info_string(const t_exec_info *info, char *buf, size_t bufsize)
{
	const char	*type_str;
	const char	*format_name_str;

	if (!info || !buf || bufsize < 64)
		return (-1);
	if (info->exec_type == EXEC_TYPE_EXECUTABLE)
		type_str = "static";
	else if (info->exec_type == EXEC_TYPE_DYNAMIC)
		type_str = "dynamic";
	else if (info->exec_type == EXEC_TYPE_SHARED_LIB)
		type_str = "shared library";
	else if (info->exec_type == EXEC_TYPE_POSITION_INDEP)
		type_str = "PIE/relocatable";
	else
		type_str = "unknown";
	format_name_str = format_name(info->format_type);
	snprintf(buf, bufsize,
		"%s %s executable, %d-bit, %d segments, entry=0x%lx, %s",
		format_name_str,
		type_str,
		info->word_size,
		info->num_segments,
		(unsigned long)info->entry_point,
		format_is_relocatable(info) ? "relocatable" : "fixed address");
	return (0);
}

void	format_print_info(const t_exec_info *info, const char *prefix)
{
	const char	*type_str;

	if (!prefix)
		prefix = "";
	printf("%sFormat:         %s\n", prefix, format_name(info->format_type));
	printf("%sWord size:      %d-bit\n", prefix, info->word_size);
	printf("%sEntry point:    0x%lx\n", prefix,
		(unsigned long)info->entry_point);
	printf("%sSegments:       %d\n", prefix, info->num_segments);
	printf("%sHull:           0x%lx - 0x%lx\n",
		prefix, (unsigned long)info->hull_start,
		(unsigned long)info->hull_end);
	if (info->exec_type == EXEC_TYPE_EXECUTABLE)
		type_str = "Statically linked";
	else if (info->exec_type == EXEC_TYPE_DYNAMIC)
		type_str = "Dynamically linked";
	else if (info->exec_type == EXEC_TYPE_SHARED_LIB)
		type_str = "Shared library";
	else if (info->exec_type == EXEC_TYPE_POSITION_INDEP)
		type_str = "Position-independent (PIE)";
	else
		type_str = "Unknown";
	printf("%sType:           %s\n", prefix, type_str);
	if (format_is_relocatable(info))
		printf("%sRelocation:     Can be loaded at any address\n", prefix);
	else
		printf("%sBase address:   0x%lx (fixed)\n",
			prefix, (unsigned long)format_get_base_address(info));
	if (info->has_dynamic)
		printf("%sDynamic info:   Yes (vaddr=0x%lx, size=%zu)\n",
			prefix, (unsigned long)info->dynamic_vaddr,
			(size_t)info->dynamic_size);
	if (info->has_interpreter)
		printf("%sInterpreter:    %s\n", prefix, info->interpreter);
}
