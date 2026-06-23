#ifndef MANIFEST_H
#define MANIFEST_H

#include <stdint.h>
#include <stddef.h>
#include "crypto.h"

#define MANIFEST_MAGIC  "piximani"
#define END_MARKER_MAGIC "pixiendm"

typedef struct {
    uint64_t offset;
    uint64_t len;
} t_resource;

#define CHACHA20_KEY_SIZE   32
#define CHACHA20_NONCE_SIZE 12

#define CRYPTO_MAX_KEY_SIZE     32
#define CRYPTO_MAX_NONCE_SIZE   16

typedef struct {
    char magic[8];
    t_resource stage2;
    t_resource guest;
    uint64_t original_size;
    uint64_t entry_point;
    uint64_t phdr_offset;
    uint64_t phnum;
    uint64_t phdr_vaddr;
    uint64_t base_offset;
    uint64_t is_pie;
    uint64_t key_external;
    uint64_t algorithm;
    uint8_t key[CRYPTO_MAX_KEY_SIZE];
    uint8_t nonce[CRYPTO_MAX_NONCE_SIZE];
    uint64_t key_size;
    uint64_t nonce_size;
} t_manifest;

typedef struct {
    char magic[8];
    uint64_t manifest_offset;
} t_end_marker;

int manifest_read(const uint8_t *file_data, size_t file_size, t_manifest *out);

#endif
