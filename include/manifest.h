#ifndef MANIFEST_H
#define MANIFEST_H

#include <stdint.h>
#include <stddef.h>
#include "crypto.h"

/* manifest format for finding the guest in a packed executable */

#define MANIFEST_MAGIC  "piximani"  /* 8 bytes */
#define END_MARKER_MAGIC "pixiendm"  /* 8 bytes */

/* t_resource entry - describes a region in the packed file */
typedef struct {
    uint64_t offset;    /* Offset in file */
    uint64_t len;       /* Length in bytes */
} t_resource;

/* ChaCha20 key and nonce sizes - kept for backward compatibility */
#define CHACHA20_KEY_SIZE   32
#define CHACHA20_NONCE_SIZE 12

/* Maximum key and nonce sizes for generic crypto interface */
#define CRYPTO_MAX_KEY_SIZE     32
#define CRYPTO_MAX_NONCE_SIZE   16

/* Encryption/compression algorithm identifiers - defined in crypto.h
 * CRYPTO_ALG_CHACHA20 = 0
 * CRYPTO_ALG_NONE     = 1
 */

/* t_manifest - describes the guest and stage2 */
typedef struct {
    char magic[8];           /* "piximani" */
    t_resource stage2;         /* Stage2 decompressor (optional for now) */
    t_resource guest;          /* Encrypted guest executable */
    uint64_t original_size;  /* Original guest size */
    uint64_t entry_point;    /* Original guest entry point */
    uint64_t phdr_offset;    /* Program headers offset in guest */
    uint64_t phnum;          /* Number of program headers */
    uint64_t phdr_vaddr;     /* Virtual address where PHDR should be mapped */
    uint64_t base_offset;    /* Base offset for PIE guests (0 for non-PIE) */
    uint64_t is_pie;         /* 1 if guest is PIE, 0 if non-PIE */
    uint64_t key_external;   /* 1 if key is from env/stdin, 0 if stored in binary */
    uint64_t algorithm;      /* Encryption/compression algorithm (CRYPTO_ALG_*) */
    uint8_t key[CRYPTO_MAX_KEY_SIZE];      /* Encryption key (zeros if key_external) */
    uint8_t nonce[CRYPTO_MAX_NONCE_SIZE];   /* Encryption nonce/IV */
    uint64_t key_size;       /* Actual key size for the algorithm used */
    uint64_t nonce_size;     /* Actual nonce size for the algorithm used */
} t_manifest;

/* End marker - found at the end of the packed file */
typedef struct {
    char magic[8];           /* "pixiendm" */
    uint64_t manifest_offset; /* Offset to manifest in file */
} t_end_marker;

/* Read manifest from a mapped file */
int manifest_read(const uint8_t *file_data, size_t file_size, t_manifest *out);

#endif /* MANIFEST_H */
