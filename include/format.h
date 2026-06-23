/* Executable Format Abstraction Layer */

#ifndef FORMAT_H
# define FORMAT_H

# include <stdint.h>
# include <stddef.h>

typedef enum {
    FORMAT_TYPE_UNKNOWN = -1,
    FORMAT_TYPE_ELF64 = 0,
    FORMAT_TYPE_PE32,
    FORMAT_TYPE_PE64,
    FORMAT_TYPE_COUNT
} t_format_type;

#define ELF_MAGIC               "\x7fELF"
#define ELF_MAGIC_SIZE          4

#define PE_MAGIC                "MZ"
#define PE_MAGIC_SIZE           2

#define MACHO_MAGIC_32          0xFEEDFACE
#define MACHO_MAGIC_64          0xFEEDFACF

#define PROT_NONE               0x0
#define PROT_READ               0x1
#define PROT_WRITE              0x2
#define PROT_EXEC               0x4

typedef struct {
    uint64_t vaddr;
    uint64_t paddr;
    uint64_t file_offset;
    uint64_t file_size;
    uint64_t mem_size;
    uint32_t prot;
    uint64_t align;
} t_format_segment;

#define FORMAT_MAX_SEGMENTS     16

typedef enum {
    EXEC_TYPE_UNKNOWN = 0,
    EXEC_TYPE_EXECUTABLE,
    EXEC_TYPE_DYNAMIC,
    EXEC_TYPE_SHARED_LIB,
    EXEC_TYPE_POSITION_INDEP
} t_exec_type;

typedef struct {
    t_format_type format_type;
    t_exec_type exec_type;
    uint64_t entry_point;
    uint16_t machine_type;
    uint16_t word_size;
    uint16_t endianness;
    t_format_segment segments[FORMAT_MAX_SEGMENTS];
    int num_segments;
    uint64_t hull_start;
    uint64_t hull_end;
    int has_dynamic;
    uint64_t dynamic_offset;
    uint64_t dynamic_vaddr;
    uint64_t dynamic_size;
    int has_interpreter;
    char interpreter[256];
    void *format_data;
    size_t format_data_size;
} t_exec_info;

typedef struct s_format_ops t_format_ops;

struct s_format_ops {
    t_format_type type;
    const char *name;
    const uint8_t *magic;
    size_t magic_size;
    int (*detect)(const uint8_t *data, size_t size);
    int (*parse)(const uint8_t *data, size_t size, t_exec_info *info);
    void (*free_info)(t_exec_info *info);
    int (*calc_hull)(const t_exec_info *info, uint64_t *hull_start, uint64_t *hull_end);
    int (*count_segments)(const t_exec_info *info);
    int (*get_segment)(const t_exec_info *info, int index, t_format_segment *segment);
    int (*is_relocatable)(const t_exec_info *info);
    uint64_t (*get_base_address)(const t_exec_info *info);
    int (*apply_relocations)(uint8_t *data, size_t size, uint64_t base_offset);
    int (*build_header)(uint8_t *buf, size_t buf_size,
                        uint64_t entry_point,
                        uint64_t phdr_offset,
                        int num_phdrs);
    size_t header_size;
    int (*build_load_phdr)(uint8_t *buf, size_t buf_size,
                           uint64_t file_offset,
                           uint64_t vaddr,
                           uint64_t file_size,
                           uint64_t mem_size,
                           uint32_t prot);
    size_t phdr_size;
    int (*build_phdr_phdr)(uint8_t *buf, size_t buf_size,
                           uint64_t phdr_offset,
                           size_t phdr_size,
                           int num_phdrs,
                           uint64_t base_addr);
    int (*build_stack_phdr)(uint8_t *buf, size_t buf_size);
};

const t_format_ops *format_get_ops(t_format_type type);
t_format_type format_detect(const uint8_t *data, size_t size);
const char *format_name(t_format_type type);
int format_is_valid(t_format_type type);
t_format_type format_type_by_name(const char *name);
int format_parse(const uint8_t *data, size_t size, t_exec_info *info);
void format_free(t_exec_info *info);
int format_calc_hull(t_exec_info *info, uint64_t *hull_start, uint64_t *hull_end);
int format_count_segments(t_exec_info *info);
int format_get_segment(t_exec_info *info, int index, t_format_segment *segment);
int format_is_relocatable(const t_exec_info *info);
uint64_t format_get_base_address(const t_exec_info *info);
int format_apply_relocations(t_exec_info *info,
                              uint8_t *data, size_t size,
                              uint64_t base_offset);
int format_is_supported(const uint8_t *data, size_t size);
int format_validate_for_packing(const t_exec_info *info);
const char *format_get_supported_names(void);
int format_get_info_string(const t_exec_info *info, char *buf, size_t bufsize);
void format_print_info(const t_exec_info *info, const char *prefix);
size_t format_header_size(t_format_type type);
size_t format_phdr_size(t_format_type type);
int format_build_header(t_format_type type,
                        uint8_t *buf, size_t buf_size,
                        uint64_t entry_point,
                        uint64_t phdr_offset,
                        int num_phdrs);
int format_build_load_phdr(t_format_type type,
                           uint8_t *buf, size_t buf_size,
                           uint64_t file_offset,
                           uint64_t vaddr,
                           uint64_t file_size,
                           uint64_t mem_size,
                           uint32_t prot);
int format_build_phdr_phdr(t_format_type type,
                           uint8_t *buf, size_t buf_size,
                           uint64_t phdr_offset,
                           int num_phdrs,
                           uint64_t base_addr);
int format_build_stack_phdr(t_format_type type,
                            uint8_t *buf, size_t buf_size);

#define FORMAT_MACHINE_X86_64   62
#define FORMAT_MACHINE_X86      3
#define FORMAT_MACHINE_ARM      40
#define FORMAT_MACHINE_AARCH64  183

#define FORMAT_WORD_32          32
#define FORMAT_WORD_64          64

#define FORMAT_ENDIAN_LITTLE    1
#define FORMAT_ENDIAN_BIG       2

#endif
