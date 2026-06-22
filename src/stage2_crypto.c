/* ============================================================================
 * Stage2 Crypto Abstraction Layer - Lightweight Runtime Implementation
 *
 * This is a minimal version of the crypto abstraction for stage2 (the runtime
 * unpacker). It differs from the packer's crypto.c in that:
 *   - No malloc/free (uses stack allocation only)
 *   - No external library dependencies
 *   - Only one-shot decryption (no streaming needed for stage2)
 *
 * To add a new algorithm for stage2:
 *   1. Define the algorithm constant in include/manifest.h
 *   2. Implement the decrypt function below
 *   3. Add to the stage2_crypto_decrypt() switch statement
 * ============================================================================ */

#include "../include/chacha20.h"
#include "../include/manifest.h"

/* ============================================================================
 * Stage2 Algorithm-Specific Implementations
 * ============================================================================ */

/* ChaCha20 one-shot decryption for stage2 */
static void stage2_chacha20_decrypt(uint8_t *data, size_t len,
                                    const uint8_t *key, const uint8_t *nonce,
                                    uint64_t counter)
{
    chacha20(data, len, key, nonce, counter);
}

/* Passthrough (no encryption) for testing */
static void stage2_passthrough_decrypt(uint8_t *data, size_t len,
                                       const uint8_t *key, const uint8_t *nonce,
                                       uint64_t counter)
{
    (void)data;
    (void)len;
    (void)key;
    (void)nonce;
    (void)counter;
    /* No operation needed - data is already plaintext */
}

/* ============================================================================
 * Stage2 Public Crypto API
 * ============================================================================ */

/* Decrypt data using the algorithm specified in the manifest
 *
 * This function is used by stage2 to decrypt the guest binary.
 * It uses stack allocation only - no malloc.
 *
 * data:       Data buffer to decrypt in-place
 * len:        Number of bytes to decrypt
 * algorithm:  Encryption algorithm identifier (from manifest)
 * key:        Encryption key (CRYPTO_MAX_KEY_SIZE bytes max)
 * nonce:      Nonce/IV (CRYPTO_MAX_NONCE_SIZE bytes max)
 * counter:    Initial block counter (usually 0)
 */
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
        default:
            /* Unknown algorithm - data remains encrypted (will likely fail) */
            break;
    }
}

/* Get human-readable algorithm name for debugging */
const char *stage2_crypto_alg_name(uint64_t algorithm)
{
    switch (algorithm) {
        case CRYPTO_ALG_CHACHA20:
            return ("chacha20");
        case CRYPTO_ALG_NONE:
            return ("none");
        default:
            return ("unknown");
    }
}
