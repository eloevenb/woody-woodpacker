/* ============================================================================
 * Crypto Abstraction Layer
 *
 * This module provides a generic interface for encryption/compression algorithms.
 * New algorithms can be added by implementing the t_crypto_ops interface and
 * registering them in the algorithm table.
 *
 * To add a new algorithm:
 *   1. Define a new CRYPTO_ALG_* constant in the crypto_algorithm enum
 *   2. Create a new source file implementing t_crypto_ops for your algorithm
 *   3. Register your algorithm in crypto.c's g_crypto_registry table
 *   4. Select your algorithm via command-line or configuration
 *
 * Currently supported algorithms:
 *   - CRYPTO_ALG_CHACHA20: ChaCha20 stream cipher
 *   - CRYPTO_ALG_NONE: No encryption (passthrough)
 *
 * Future additions could include:
 *   - AES-256-GCM (authenticated encryption)
 *   - ChaCha20-Poly1305 (authenticated encryption)
 *   - LZMA compression
 *   - Zstd compression
 * ============================================================================ */

#ifndef CRYPTO_H
# define CRYPTO_H

# include <stdint.h>
# include <stddef.h>

/* ============================================================================
 * Algorithm Identifiers
 * ============================================================================ */

typedef enum {
    CRYPTO_ALG_CHACHA20 = 0,    /* ChaCha20 stream cipher (default) */
    CRYPTO_ALG_NONE,            /* No encryption (passthrough, for testing) */
    /* Add new algorithms here:
     * CRYPTO_ALG_AES_GCM,
     * CRYPTO_ALG_CHACHA20_POLY1305,
     * CRYPTO_ALG_LZMA,
     * CRYPTO_ALG_ZSTD,
     */
    CRYPTO_ALG_COUNT            /* Number of supported algorithms */
} t_crypto_algorithm;

/* ============================================================================
 * Key/Nonce Sizes
 * ============================================================================ */

/* Maximum key size across all algorithms (32 bytes = 256 bits) */
#define CRYPTO_MAX_KEY_SIZE     32

/* Maximum nonce size across all algorithms (16 bytes = 128 bits) */
#define CRYPTO_MAX_NONCE_SIZE   16

/* Algorithm-specific sizes */
#define CHACHA20_KEY_SIZE       32
#define CHACHA20_NONCE_SIZE     12

/* ============================================================================
 * Crypto Operations Interface
 *
 * Each algorithm implements this interface. All functions must be provided.
 * ============================================================================ */

typedef struct s_crypto_ops t_crypto_ops;

struct s_crypto_ops {
    /* Algorithm identifier */
    t_crypto_algorithm alg;

    /* Human-readable name */
    const char *name;

    /* Required key size in bytes (0 if no key needed) */
    size_t key_size;

    /* Required nonce/IV size in bytes (0 if no nonce needed) */
    size_t nonce_size;

    /* =========================================================================
     * Initialize encryption/decryption context
     *
     * ctx:        Opaque context pointer (algorithm-specific structure)
     * key:        Encryption key (key_size bytes)
     * nonce:      Nonce/IV (nonce_size bytes), may be NULL if not needed
     * counter:    Initial block counter (usually 0)
     *
     * Returns 0 on success, -1 on failure
     * ========================================================================= */
    int (*init)(void *ctx, const uint8_t *key, const uint8_t *nonce, uint64_t counter);

    /* =========================================================================
     * Encrypt/decrypt data in-place
     *
     * For stream ciphers and symmetric encryption, encryption and decryption
     * are the same operation (XOR with keystream).
     *
     * ctx:        Context initialized by init()
     * data:       Data buffer to encrypt/decrypt in-place
     * len:        Number of bytes to process
     *
     * Returns number of bytes processed, or 0 on error
     * ========================================================================= */
    size_t (*crypt)(void *ctx, uint8_t *data, size_t len);

    /* =========================================================================
     * Generate a random key suitable for this algorithm
     *
     * Uses rdrand or /dev/urandom as entropy source.
     *
     * key:        Output buffer (must be at least key_size bytes)
     *
     * Returns 0 on success, -1 on failure
     * ========================================================================= */
    int (*random_key)(uint8_t *key);

    /* =========================================================================
     * Generate a random nonce/IV suitable for this algorithm
     *
     * Uses rdrand or /dev/urandom as entropy source.
     *
     * nonce:      Output buffer (must be at least nonce_size bytes)
     *
     * Returns 0 on success, -1 on failure
     * ========================================================================= */
    int (*random_nonce)(uint8_t *nonce);
};

/* ============================================================================
 * Crypto State (for streaming operations)
 * ============================================================================ */

#define CRYPTO_CHUNK_SIZE   65536   /* 64KB chunks for streaming */

typedef struct {
    t_crypto_algorithm alg;         /* Selected algorithm */
    const t_crypto_ops *ops;        /* Algorithm operations */
    void *ctx;                      /* Algorithm-specific context */
    uint8_t chunk[CRYPTO_CHUNK_SIZE]; /* Working buffer for streaming */
} t_crypto_state;

/* ============================================================================
 * High-Level API
 * ============================================================================ */

/* Get operations for a specific algorithm
 * Returns NULL if algorithm is not supported
 */
const t_crypto_ops *crypto_get_ops(t_crypto_algorithm alg);

/* Get algorithm by name (case-insensitive)
 * Returns CRYPTO_ALG_COUNT if not found
 */
t_crypto_algorithm crypto_alg_by_name(const char *name);

/* Get human-readable name for an algorithm
 * Returns "UNKNOWN" if algorithm is invalid
 */
const char *crypto_alg_name(t_crypto_algorithm alg);

/* Validate that an algorithm is supported
 * Returns 1 if valid, 0 if not
 */
int crypto_alg_is_valid(t_crypto_algorithm alg);

/* ============================================================================
 * Streaming Encryption API (for packer)
 * ============================================================================ */

/* Initialize crypto state for encryption
 *
 * state:      Crypto state structure to initialize
 * alg:        Algorithm to use
 * key:        Encryption key (algorithm-specific size)
 * nonce:      Nonce/IV (algorithm-specific size)
 *
 * Returns 0 on success, -1 on failure
 */
int crypto_init(t_crypto_state *state, t_crypto_algorithm alg,
                const uint8_t *key, const uint8_t *nonce);

/* Cleanup crypto state
 * Frees any allocated algorithm-specific context
 */
void crypto_cleanup(t_crypto_state *state);

/* Encrypt and write data in streaming chunks
 *
 * fd:         Output file descriptor
 * state:      Initialized crypto state
 * data:       Data to encrypt
 * size:       Number of bytes to encrypt
 *
 * This function processes data in chunks to keep memory usage constant.
 *
 * Returns 0 on success, -1 on failure
 */
int crypto_encrypt_stream(int fd, t_crypto_state *state,
                          const uint8_t *data, size_t size);

/* ============================================================================
 * One-Shot Decryption API (for stage2)
 * ============================================================================ */

/* Decrypt data in-place using the specified algorithm
 *
 * data:       Data buffer to decrypt in-place
 * len:        Number of bytes to decrypt
 * alg:        Algorithm that was used for encryption
 * key:        Encryption key (algorithm-specific size)
 * nonce:      Nonce/IV (algorithm-specific size)
 * counter:    Initial block counter (usually 0)
 */
void crypto_decrypt(uint8_t *data, size_t len, t_crypto_algorithm alg,
                    const uint8_t *key, const uint8_t *nonce, uint64_t counter);

/* ============================================================================
 * Key/Nonce Generation API
 * ============================================================================ */

/* Generate a random key for the specified algorithm
 * Returns 0 on success, -1 on failure
 */
int crypto_random_key(t_crypto_algorithm alg, uint8_t *key);

/* Generate a random nonce for the specified algorithm
 * Returns 0 on success, -1 on failure
 */
int crypto_random_nonce(t_crypto_algorithm alg, uint8_t *nonce);

/* Get required key size for an algorithm
 * Returns 0 if algorithm is invalid or doesn't need a key
 */
size_t crypto_key_size(t_crypto_algorithm alg);

/* Get required nonce size for an algorithm
 * Returns 0 if algorithm is invalid or doesn't need a nonce
 */
size_t crypto_nonce_size(t_crypto_algorithm alg);

#endif /* CRYPTO_H */
