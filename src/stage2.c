/* stage2: Guest loader (Part 18)
 *
 * Stage2 is mapped "out of the way" by stage1.
 * Its job is:
 * 1. Read t_manifest from packed executable
 * 2. Decrypt guest
 * 3. Map guest at its fixed address (or any address for PIE)
 * 4. Update auxiliary vectors
 * 5. Jump to guest entry point (or interpreter if guest is dynamically linked)
 *
 * The two-stage approach allows the guest to be loaded at its expected
 * address without conflicting with stage1, which shares the packed
 * executable's memory layout (and thus the correct brk).
 */

#include "../include/libft.h"
#include "../include/elf.h"
#include "../include/manifest.h"
#include "../include/loader.h"
#include "../include/stage2_crypto.h"

/* Entry point called from stage1
 * stack_top: the original stack pointer from when the packed executable started
 *
 * We need to preserve this stack for the guest, as it contains:
 * - argc, argv, envp, auxv
 */

/* _start is the actual entry point for -nostdlib executables
 * called by stage1 with the stack_top in %rdi
 */
__attribute__((naked))
void _start(void) {
    __asm__ volatile (
        "movq %rdi, %rsp\n"
        "andq $-16, %rsp\n"
        "subq $8, %rsp\n"
        "call stage2_main\n"
        "int3\n"
    );
}

/* Alias for backward compatibility - stage1 looks for 'entry' */
__attribute__((alias("_start")))
void entry(void);

/* Open and map /proc/self/exe to read the t_manifest */
static int open_self(t_file *self) {
    const char self_path[] = "/proc/self/exe";
    if (file_open(self, self_path, O_RDONLY) < 0)
        return (-1);

    if (file_map(self, PROT_READ) < 0) {
        file_close(self);
        return (-1);
    }
    return (0);
}

/* Get environment variables from stack
 * Stack layout: argc, argv[0..argc-1], NULL, envp[0..n], NULL, auxv...
 * Returns pointer to envp array (NULL-terminated)
 */
static char **get_envp_from_stack(void *stack_top) {
    long *sp = (long *)stack_top;
    int argc = (int)*sp;
    sp += 1 + argc + 1;
    return (char **)sp;
}

/* Get environment variable value by name */
static char *getenv_from_stack(void *stack_top, const char *name) {
    char **envp = get_envp_from_stack(stack_top);
    size_t name_len = ft_strlen(name);

    for (int i = 0; envp[i]; i++) {
        if (ft_strncmp(envp[i], name, name_len) == 0 && envp[i][name_len] == '=') {
            return (envp[i] + name_len + 1);
        }
    }
    return (NULL);
}

/* Convert hex character to nibble (0-15), returns -1 on invalid */
static int hex_char_to_nibble(char c) {
    if (c >= '0' && c <= '9')
        return (c - '0');
    if (c >= 'a' && c <= 'f')
        return (c - 'a' + 10);
    if (c >= 'A' && c <= 'F')
        return (c - 'A' + 10);
    return (-1);
}

/* Parse hex string (64 chars for 32 bytes) into key buffer
 * Returns 0 on success, -1 on failure
 */
static int parse_hex_key(const char *hex, uint8_t *key, size_t key_len) {
    size_t hex_len = 0;
    while (hex[hex_len])
        hex_len++;

    if (hex_len != key_len * 2)
        return (-1);

    for (size_t i = 0; i < key_len; i++) {
        int high = hex_char_to_nibble(hex[i * 2]);
        int low = hex_char_to_nibble(hex[i * 2 + 1]);
        if (high < 0 || low < 0)
            return (-1);
        key[i] = (high << 4) | low;
    }
    return (0);
}

/* Read key from stdin (prompt and read hex string)
 * Returns 0 on success, -1 on failure
 */
static int read_key_from_stdin(uint8_t *key, size_t key_len) {
    const char prompt[] = "Enter decryption key (64 hex chars): ";
    sys_write(STDOUT_FILENO, prompt, sizeof(prompt) - 1);

    char buf[128];
    long n = sys_read(STDIN_FILENO, buf, sizeof(buf) - 1);
    if (n <= 0)
        return (-1);

    if (n > 0 && buf[n - 1] == '\n')
        buf[n - 1] = '\0';
    else
        buf[n] = '\0';

    return (parse_hex_key(buf, key, key_len));
}

/* Get decryption key from t_manifest, env, or stdin
 * Returns 0 on success, -1 on failure
 */
static int get_decryption_key(void *stack_top, const t_manifest *manifest, uint8_t *key_out, size_t key_size) {
    if (!manifest->key_external) {
        ft_memcpy(key_out, manifest->key, key_size);
        return (0);
    }

    char *env_key = getenv_from_stack(stack_top, "WOODY_KEY");
    if (env_key) {
        if (parse_hex_key(env_key, key_out, key_size) == 0)
            return (0);
        const char err[] = "woody: Invalid WOODY_KEY format\n";
        sys_write(STDERR_FILENO, err, sizeof(err) - 1);
    }

    return (read_key_from_stdin(key_out, key_size));
}

/* Decrypt the guest binary from the packed executable */
static uint8_t *decrypt_guest(t_file *self, const t_manifest *manifest, void *stack_top) {
    uint8_t *decrypted = sys_mmap(NULL, manifest->original_size,
                                      PROT_READ | PROT_WRITE,
                                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (decrypted == MAP_FAILED)
        return (NULL);

    uint8_t key[CRYPTO_MAX_KEY_SIZE];
    size_t key_size = manifest->key_size < CRYPTO_MAX_KEY_SIZE ? manifest->key_size : CRYPTO_MAX_KEY_SIZE;
    if (get_decryption_key(stack_top, manifest, key, key_size) < 0) {
        sys_munmap(decrypted, manifest->original_size);
        return (NULL);
    }

    const uint8_t *encrypted = (const uint8_t *)self->map + manifest->guest.offset;
    ft_memcpy(decrypted, encrypted, manifest->original_size);

    stage2_crypto_decrypt(decrypted, manifest->original_size,
                          manifest->algorithm, key, manifest->nonce, 0);

    return (decrypted);
}

/* Find the interpreter path from PT_INTERP program header */
static const char *find_interpreter(t_elf64_ehdr *ehdr, uint8_t *data) {
    t_elf64_phdr *phdr = (t_elf64_phdr *)(data + ehdr->e_phoff);

    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_INTERP)
            return (const char *)(data + phdr[i].p_offset);
    }
    return (NULL);
}

/* Update aux vectors for interpreter launch (AT_PHDR, AT_PHNUM, AT_ENTRY point to guest) */
static void update_auxv_for_interp(void *stack_top, t_elf64_ehdr *guest_ehdr,
                                   const t_loaded_object *guest_obj, uint64_t base_offset,
                                   uint64_t interp_base) {
    t_auxv *at_phdr = loader_find_auxv(stack_top, AT_PHDR);
    if (at_phdr) {
        uint64_t guest_phdr_addr = guest_obj->is_relocatable
            ? base_offset + guest_ehdr->e_phoff
            : guest_obj->hull_start + guest_ehdr->e_phoff;
        at_phdr->value = guest_phdr_addr;
    }

    t_auxv *at_phnum = loader_find_auxv(stack_top, AT_PHNUM);
    if (at_phnum)
        at_phnum->value = guest_ehdr->e_phnum;

    t_auxv *at_entry = loader_find_auxv(stack_top, AT_ENTRY);
    if (at_entry) {
        uint64_t guest_entry = guest_obj->is_relocatable
            ? base_offset + guest_ehdr->e_entry
            : guest_ehdr->e_entry;
        at_entry->value = guest_entry;
    }

    t_auxv *at_base = loader_find_auxv(stack_top, AT_BASE);
    if (at_base)
        at_base->value = interp_base;
}

/* Load and launch interpreter for dynamically linked guest */
static int launch_with_interpreter(void *stack_top, t_loaded_object *guest_obj,
                                   uint8_t *decrypted, t_elf64_ehdr *guest_ehdr,
                                   uint64_t base_offset, const char *interp_path) {
    if (guest_obj->is_relocatable)
        guest_obj->preferred_base = base_offset;

    if (loader_load_segments(guest_obj, decrypted) < 0)
        return (-1);

    t_file interp_file;
    if (file_open(&interp_file, interp_path, O_RDONLY) < 0) {
        loader_free(guest_obj);
        return (-1);
    }

    if (file_map(&interp_file, PROT_READ) < 0) {
        file_close(&interp_file);
        loader_free(guest_obj);
        return (-1);
    }

    t_loaded_object interp_obj;
    if (loader_parse_elf(interp_file.map, interp_file.size, &interp_obj) < 0) {
        file_close(&interp_file);
        loader_free(guest_obj);
        return (-1);
    }

    if (!interp_obj.is_relocatable) {
        file_close(&interp_file);
        loader_free(guest_obj);
        return (-1);
    }

    if (loader_load_segments(&interp_obj, interp_file.map) < 0) {
        loader_free(&interp_obj);
        file_close(&interp_file);
        loader_free(guest_obj);
        return (-1);
    }

    loader_apply_relocations(&interp_obj, interp_file.map);
    file_close(&interp_file);

    update_auxv_for_interp(stack_top, guest_ehdr, guest_obj, base_offset, interp_obj.base_offset);

    sys_munmap(decrypted, guest_ehdr->e_ehsize + guest_ehdr->e_phentsize * guest_ehdr->e_phnum);

    loader_launch(stack_top, interp_obj.entry_point);
    return (-1);
}

/* Update aux vectors for direct guest launch */
static void update_auxv_for_guest(void *stack_top, const t_loaded_object *guest_obj,
                                  uint64_t e_phoff, uint64_t e_phnum) {
    t_auxv *at_phdr = loader_find_auxv(stack_top, AT_PHDR);
    if (at_phdr) {
        uint64_t new_phdr = guest_obj->is_relocatable
            ? guest_obj->base_offset + e_phoff
            : guest_obj->hull_start + e_phoff;
        at_phdr->value = new_phdr;
    }

    t_auxv *at_phnum = loader_find_auxv(stack_top, AT_PHNUM);
    if (at_phnum)
        at_phnum->value = e_phnum;

    t_auxv *at_entry = loader_find_auxv(stack_top, AT_ENTRY);
    if (at_entry)
        at_entry->value = guest_obj->entry_point;

    t_auxv *at_base = loader_find_auxv(stack_top, AT_BASE);
    if (at_base)
        at_base->value = guest_obj->is_relocatable ? guest_obj->base_offset : 0;
}

/* Load and launch statically linked guest */
static int launch_static_guest(void *stack_top, t_loaded_object *guest_obj,
                               uint8_t *decrypted, t_elf64_ehdr *guest_ehdr,
                               uint64_t base_offset, size_t decrypted_size) {
    if (guest_obj->is_relocatable)
        guest_obj->preferred_base = base_offset;

    if (loader_load_segments(guest_obj, decrypted) < 0)
        return (-1);

    uint64_t guest_e_phoff = guest_ehdr->e_phoff;
    uint64_t guest_e_phnum = guest_ehdr->e_phnum;

    sys_munmap(decrypted, decrypted_size);

    update_auxv_for_guest(stack_top, guest_obj, guest_e_phoff, guest_e_phnum);

    loader_launch(stack_top, guest_obj->entry_point);
    return (-1);
}

/* Main stage2 logic */
__attribute__((used))
static int stage2_main(void *stack_top) {
    t_file self;
    if (open_self(&self) < 0)
        return (1);

    t_manifest t_manifest;
    if (manifest_read(self.map, self.size, &t_manifest) < 0) {
        file_close(&self);
        return (1);
    }

    uint8_t *decrypted = decrypt_guest(&self, &t_manifest, stack_top);
    file_close(&self);
    if (!decrypted)
        return (1);

    t_loaded_object guest_obj;
    if (loader_parse_elf(decrypted, t_manifest.original_size, &guest_obj) < 0) {
        sys_munmap(decrypted, t_manifest.original_size);
        return (1);
    }

    t_elf64_ehdr *guest_ehdr = (t_elf64_ehdr *)decrypted;
    const char *interp_path = find_interpreter(guest_ehdr, decrypted);

    uint64_t base_offset = t_manifest.base_offset;

    if (interp_path) {
        if (launch_with_interpreter(stack_top, &guest_obj, decrypted, guest_ehdr,
                                    base_offset, interp_path) < 0) {
            loader_free(&guest_obj);
            sys_munmap(decrypted, t_manifest.original_size);
            return (1);
        }
    } else {
        if (launch_static_guest(stack_top, &guest_obj, decrypted, guest_ehdr,
                                base_offset, t_manifest.original_size) < 0) {
            loader_free(&guest_obj);
            sys_munmap(decrypted, t_manifest.original_size);
            return (1);
        }
    }

    return (1);
}
