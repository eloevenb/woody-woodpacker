/* ============================================================================
 * Crypto Module - ChaCha20 Stream Encryption
 *
 * Simple streaming encryption interface for the packer.
 * Since we only use ChaCha20, there's no need for a complex abstraction layer.
 * ============================================================================ */

#ifndef CRYPTO_H
# define CRYPTO_H

# include <stdint.h>
# include <stddef.h>

/* ChaCha20 constants */
# define CHACHA20_KEY_SIZE      32
# define CHACHA20_NONCE_SIZE    12
# define CRYPTO_CHUNK_SIZE      65536   /* 64KB chunks for streaming */

/* Streaming encryption state */
typedef struct {
    uint32_t chacha_state[16];
    uint8_t keystream[64];
    size_t keystream_pos;
    uint8_t chunk[CRYPTO_CHUNK_SIZE];
} t_crypto_state;

/* Initialize streaming encryption state
 * key: 32 bytes, nonce: 12 bytes
 * Returns 0 on success, -1 on failure
 */
int crypto_init(t_crypto_state *state, const uint8_t *key, const uint8_t *nonce);

/* Cleanup crypto state (currently no-op, for future compatibility) */
void crypto_cleanup(t_crypto_state *state);

/* Encrypt data and write to file descriptor
 * Processes data in chunks to keep memory usage constant.
 * Returns 0 on success, -1 on failure
 */
int crypto_encrypt_stream(int fd, t_crypto_state *state,
                          const uint8_t *data, size_t size);

#endif /* CRYPTO_H */
