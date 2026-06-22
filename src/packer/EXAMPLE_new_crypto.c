/* ============================================================================
 * Example: Adding a New Encryption/Compression Algorithm
 *
 * This file demonstrates how to add a new algorithm to the crypto abstraction.
 * It shows both the packer side and stage2 side implementations.
 *
 * For this example, let's pretend we're adding AES-256-GCM encryption.
 * ============================================================================ */

/* ============================================================================
 * STEP 1: Define the algorithm identifier in include/crypto.h
 * ============================================================================
 *
 * Add to the t_crypto_algorithm enum:
 *
 * typedef enum {
 *     CRYPTO_ALG_CHACHA20 = 0,
 *     CRYPTO_ALG_NONE,
 *     CRYPTO_ALG_AES_GCM,     // <-- Add this line
 *     CRYPTO_ALG_COUNT
 * } t_crypto_algorithm;
 */

/* ============================================================================
 * STEP 2: Create the packer-side implementation (src/packer/aes_gcm_crypto.c)
 * ============================================================================
 *
 * This implements the t_crypto_ops interface for your algorithm.
 */

#if 0  // This is example code - not compiled

#include <string.h>
#include <stdlib.h>
#include "../../include/crypto.h"

/* Include your algorithm's implementation */
// #include "../../lib/aes_gcm.h"

/* ============================================================================
 * Algorithm-Specific Context
 * ============================================================================ */

typedef struct {
    // Your algorithm's context structure
    // For example:
    // aes_gcm_ctx aes_ctx;
    uint8_t auth_tag[16];
} t_aes_gcm_crypto_ctx;

/* ============================================================================
 * t_crypto_ops Implementation
 * ============================================================================ */

static int aes_gcm_crypto_init(void *ctx, const uint8_t *key, const uint8_t *nonce, uint64_t counter)
{
    t_aes_gcm_crypto_ctx *aes_ctx = (t_aes_gcm_crypto_ctx *)ctx;

    if (!aes_ctx || !key || !nonce)
        return (-1);

    // Initialize your algorithm context
    // aes_gcm_init(&aes_ctx->aes_ctx, key, nonce, counter);

    (void)aes_ctx;
    (void)key;
    (void)nonce;
    (void)counter;

    return (0);
}

static size_t aes_gcm_crypto_crypt(void *ctx, uint8_t *data, size_t len)
{
    t_aes_gcm_crypto_ctx *aes_ctx = (t_aes_gcm_crypto_ctx *)ctx;

    if (!aes_ctx || !data)
        return (0);

    // Encrypt/decrypt data in-place
    // For authenticated encryption, you might need separate encrypt/decrypt
    // For this example, we just pretend:
    // aes_gcm_crypt(&aes_ctx->aes_ctx, data, len);

    (void)aes_ctx;
    return (len);
}

static int aes_gcm_crypto_random_key(uint8_t *key)
{
    // Generate 32 random bytes for AES-256
    // This should use the same random source as chacha20_random_key
    // You can copy the implementation from lib/chacha20.c:get_random_bytes()

    (void)key;
    return (0);  // Replace with actual implementation
}

static int aes_gcm_crypto_random_nonce(uint8_t *nonce)
{
    // Generate random nonce (12 bytes for GCM)

    (void)nonce;
    return (0);  // Replace with actual implementation
}

/* ============================================================================
 * Public Operations Structure
 * ============================================================================ */

const t_crypto_ops g_aes_gcm_ops = {
    .alg = CRYPTO_ALG_AES_GCM,
    .name = "aes-gcm",
    .key_size = 32,          /* 256 bits for AES-256 */
    .nonce_size = 12,        /* 96 bits for GCM */
    .init = aes_gcm_crypto_init,
    .crypt = aes_gcm_crypto_crypt,
    .random_key = aes_gcm_crypto_random_key,
    .random_nonce = aes_gcm_crypto_random_nonce
};

#endif  // End of example code

/* ============================================================================
 * STEP 3: Register in src/packer/crypto.c
 * ============================================================================
 *
 * Add to g_crypto_registry:
 *
 * extern const t_crypto_ops g_aes_gcm_ops;  // Add this declaration
 *
 * static const t_crypto_ops *g_crypto_registry[CRYPTO_ALG_COUNT] = {
 *     [CRYPTO_ALG_CHACHA20] = &g_chacha20_ops,
 *     [CRYPTO_ALG_NONE]     = &g_passthrough_ops,
 *     [CRYPTO_ALG_AES_GCM] = &g_aes_gcm_ops,  // <-- Add this line
 * };
 */

/* ============================================================================
 * STEP 4: Create stage2-side implementation (src/stage2_crypto.c update)
 * ============================================================================
 *
 * Update stage2_crypto.c to support the new algorithm for runtime decryption.
 */

#if 0  // Example additions to src/stage2_crypto.c

/* Add to stage2_crypto.c: */

static void stage2_aes_gcm_decrypt(uint8_t *data, size_t len,
                                   const uint8_t *key, const uint8_t *nonce,
                                   uint64_t counter)
{
    // Implement decryption for stage2
    // This should not use malloc - use stack allocation only

    // Example structure (adjust based on your algorithm):
    // aes_gcm_ctx ctx;
    // aes_gcm_init(&ctx, key, nonce, counter);
    // aes_gcm_crypt(&ctx, data, len);

    (void)data;
    (void)len;
    (void)key;
    (void)nonce;
    (void)counter;
}

/* Then update stage2_crypto_decrypt() switch statement: */

void stage2_crypto_decrypt(uint8_t *data, size_t len, uint64_t algorithm,
                           const uint8_t *key, const uint8_t *nonce,
                           uint64_t counter)
{
    switch (algorithm) {
        case CRYPTO_ALG_CHACHA20:
            stage2_chacha20_decrypt(data, len, key, nonce, counter);
            break;
        case CRYPTO_ALG_NONE:
            stage2_passthrough_decrypt(data, len, key, nonce, counter);
            break;
        case CRYPTO_ALG_AES_GCM:   // <-- Add this case
            stage2_aes_gcm_decrypt(data, len, key, nonce, counter);
            break;
        default:
            break;
    }
}

/* Also update stage2_crypto_alg_name(): */

const char *stage2_crypto_alg_name(uint64_t algorithm)
{
    switch (algorithm) {
        case CRYPTO_ALG_CHACHA20:
            return ("chacha20");
        case CRYPTO_ALG_NONE:
            return ("none");
        case CRYPTO_ALG_AES_GCM:   // <-- Add this case
            return ("aes-gcm");
        default:
            return ("unknown");
    }
}

#endif  // End of example code

/* ============================================================================
 * STEP 5: Update Makefile
 * ============================================================================
 *
 * Add your new source files to the appropriate lists:
 *
 * PACKER_SRCS += src/packer/aes_gcm_crypto.c
 * PACKER_OBJS += obj/packer_mod_aes_gcm_crypto.o
 *
 * If you have a library implementation:
 * LIB_SRCS += lib/aes_gcm.c
 * PACKER_LIB_SRCS += lib/aes_gcm.c
 */

/* ============================================================================
 * STEP 6: Switch algorithms in src/packer.c
 * ============================================================================
 *
 * Change the default algorithm:
 *
 * #define DEFAULT_ALGORITHM   CRYPTO_ALG_AES_GCM
 *
 * Or make it configurable via command-line by adding a new flag
 * and using crypto_alg_by_name() to parse the algorithm name.
 */

/* ============================================================================
 * SUMMARY
 * ============================================================================
 *
 * Files to create/modify:
 *   1. include/crypto.h - Add CRYPTO_ALG_* enum value
 *   2. src/packer/aes_gcm_crypto.c - Packer-side implementation
 *   3. src/packer/crypto.c - Register in g_crypto_registry
 *   4. src/stage2_crypto.c - Add stage2-side decryption
 *   5. include/stage2_crypto.h - Add algorithm name case (optional)
 *   6. Makefile - Add new source files
 *   7. src/packer.c - Change DEFAULT_ALGORITHM or add CLI option
 *
 * The abstraction layer handles all the rest:
 *   - Manifest will store the algorithm type automatically
 *   - Key/nonce sizes are taken from t_crypto_ops
 *   - Stage2 will automatically use the correct algorithm from manifest
 */
