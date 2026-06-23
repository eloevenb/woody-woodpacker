/* Format Abstraction Layer - Core Implementation
 *
 * This module implements the high-level format API and format registry.
 * New formats are registered in the g_format_registry table.
 */

#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include "../../include/format.h"
#include "../../include/elf.h"
#include "../../include/packer_internal.h"

/* Forward declarations */
extern const t_format_ops g_elf64_format_ops;
extern const t_format_ops g_pe32_format_ops;
extern const t_format_ops g_pe64_format_ops;

/* Format registry table */
static const t_format_ops *g_format_registry[FORMAT_TYPE_COUNT] = {
    [FORMAT_TYPE_ELF64] = &g_elf64_format_ops,
    [FORMAT_TYPE_PE32] = &g_pe32_format_ops,
    [FORMAT_TYPE_PE64] = &g_pe64_format_ops,
};

const t_format_ops *format_get_ops(t_format_type type)
{
    if (type < 0 || type >= FORMAT_TYPE_COUNT)
        return (NULL);
    return (g_format_registry[type]);
}

t_format_type format_detect(const uint8_t *data, size_t size)
{
    if (!data || size < 4)
        return (FORMAT_TYPE_UNKNOWN);

    for (int i = 0; i < FORMAT_TYPE_COUNT; i++) {
        const t_format_ops *ops = g_format_registry[i];
        if (ops && ops->detect && ops->detect(data, size))
            return (ops->type);
    }

    return (FORMAT_TYPE_UNKNOWN);
}

const char *format_name(t_format_type type)
{
    const t_format_ops *ops = format_get_ops(type);
    if (ops)
        return (ops->name);
    return ("UNKNOWN");
}

int format_is_valid(t_format_type type)
{
    return (type >= 0 && type < FORMAT_TYPE_COUNT && g_format_registry[type] != NULL);
}

t_format_type format_type_by_name(const char *name)
{
    if (!name)
        return (FORMAT_TYPE_UNKNOWN);

    for (int i = 0; i < FORMAT_TYPE_COUNT; i++) {
        const t_format_ops *ops = g_format_registry[i];
        if (ops && strcasecmp(name, ops->name) == 0)
            return (ops->type);
    }

    return (FORMAT_TYPE_UNKNOWN);
}

int format_parse(const uint8_t *data, size_t size, t_exec_info *info)
{
    if (!data || !info)
        return (-1);

    memset(info, 0, sizeof(t_exec_info));

    t_format_type type = format_detect(data, size);
    if (type == FORMAT_TYPE_UNKNOWN) {
        return (-1);
    }

    const t_format_ops *ops = format_get_ops(type);
    if (!ops || !ops->parse)
        return (-1);

    info->format_type = type;
    return (ops->parse(data, size, info));
}

void format_free(t_exec_info *info)
{
    if (!info)
        return;

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (ops && ops->free_info)
        ops->free_info(info);

    memset(info, 0, sizeof(t_exec_info));
}

int format_calc_hull(t_exec_info *info, uint64_t *hull_start, uint64_t *hull_end)
{
    if (!info)
        return (-1);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->calc_hull)
        return (-1);

    return (ops->calc_hull(info, hull_start, hull_end));
}

int format_count_segments(t_exec_info *info)
{
    if (!info)
        return (-1);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->count_segments)
        return (-1);

    return (ops->count_segments(info));
}

int format_get_segment(t_exec_info *info, int index, t_format_segment *segment)
{
    if (!info || !segment)
        return (-1);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->get_segment)
        return (-1);

    return (ops->get_segment(info, index, segment));
}

int format_is_relocatable(const t_exec_info *info)
{
    if (!info)
        return (0);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->is_relocatable)
        return (0);

    return (ops->is_relocatable(info));
}

uint64_t format_get_base_address(const t_exec_info *info)
{
    if (!info)
        return (0);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->get_base_address)
        return (0);

    return (ops->get_base_address(info));
}

int format_apply_relocations(t_exec_info *info,
                              uint8_t *data, size_t size,
                              uint64_t base_offset)
{
    if (!info)
        return (-1);

    const t_format_ops *ops = format_get_ops(info->format_type);
    if (!ops || !ops->apply_relocations)
        return (-1);

    return (ops->apply_relocations(data, size, base_offset));
}

size_t format_header_size(t_format_type type)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops)
        return (0);
    return (ops->header_size);
}

size_t format_phdr_size(t_format_type type)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops)
        return (0);
    return (ops->phdr_size);
}

int format_build_header(t_format_type type,
                        uint8_t *buf, size_t buf_size,
                        uint64_t entry_point,
                        uint64_t phdr_offset,
                        int num_phdrs)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops || !ops->build_header)
        return (-1);

    return (ops->build_header(buf, buf_size, entry_point, phdr_offset, num_phdrs));
}

int format_build_load_phdr(t_format_type type,
                           uint8_t *buf, size_t buf_size,
                           uint64_t file_offset,
                           uint64_t vaddr,
                           uint64_t file_size,
                           uint64_t mem_size,
                           uint32_t prot)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops || !ops->build_load_phdr)
        return (-1);

    return (ops->build_load_phdr(buf, buf_size, file_offset, vaddr,
                                  file_size, mem_size, prot));
}

int format_build_phdr_phdr(t_format_type type,
                           uint8_t *buf, size_t buf_size,
                           uint64_t phdr_offset,
                           int num_phdrs,
                           uint64_t base_addr)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops || !ops->build_phdr_phdr)
        return (-1);

    return (ops->build_phdr_phdr(buf, buf_size, phdr_offset,
                                  ops->phdr_size, num_phdrs, base_addr));
}

int format_build_stack_phdr(t_format_type type,
                            uint8_t *buf, size_t buf_size)
{
    const t_format_ops *ops = format_get_ops(type);
    if (!ops || !ops->build_stack_phdr)
        return (0);

    return (ops->build_stack_phdr(buf, buf_size));
}
