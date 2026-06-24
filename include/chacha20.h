#ifndef CHACHA20_H
# define CHACHA20_H

# include <stdint.h>
# include <stddef.h>

/* ChaCha20 constants */
# define CHACHA20_KEY_SIZE 32
# define CHACHA20_NONCE_SIZE 12
# define CHACHA20_BLOCK_SIZE 64
# define CHACHA20_ROUNDS 20

/* ChaCha20 context */
typedef struct {
    uint32_t state[16];
    uint8_t keystream[CHACHA20_BLOCK_SIZE];
    size_t keystream_pos;
} t_chacha20_ctx;

/* Initialize ChaCha20 context with key and nonce
 * key: 32 bytes
 * nonce: 12 bytes
 * counter: 64-bit block counter (usually starts at 0)
 */
void chacha20_init(t_chacha20_ctx *ctx, const uint8_t *key,
                   const uint8_t *nonce, uint64_t counter);

/* Encrypt/decrypt data (in-place, same operation for both)
 * Returns number of bytes processed
 */
size_t chacha20_crypt(t_chacha20_ctx *ctx, uint8_t *data, size_t len);

/* Generate random key (32 bytes) - uses rdrand or /dev/urandom fallback */
int chacha20_random_key(uint8_t *key);

/* Generate random nonce (12 bytes) */
int chacha20_random_nonce(uint8_t *nonce);

/* Simple API: one-shot encrypt/decrypt
 * key: 32 bytes, nonce: 12 bytes, counter: usually 0
 */
void chacha20(uint8_t *data, size_t len, const uint8_t *key,
              const uint8_t *nonce, uint64_t counter);

#endif /* CHACHA20_H */
