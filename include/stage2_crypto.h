/* ============================================================================
 * Stage2 Crypto Abstraction Layer - Header
 *
 * Lightweight crypto interface for stage2 runtime unpacking.
 * See src/stage2_crypto.c for implementation details.
 * ============================================================================ */

#ifndef STAGE2_CRYPTO_H
# define STAGE2_CRYPTO_H

# include <stdint.h>
# include <stddef.h>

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
                           uint64_t counter);

/* Get human-readable algorithm name for debugging */
const char *stage2_crypto_alg_name(uint64_t algorithm);

#endif /* STAGE2_CRYPTO_H */
