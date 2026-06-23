/* ChaCha20 Algorithm Module - Crypto Interface Implementation
 *
 * This module implements the t_crypto_ops interface for ChaCha20.
 * It wraps the existing chacha20 implementation from lib/chacha20.c
 * to work with the generic crypto abstraction layer.
 */

#include <string.h>
#include <stdlib.h>
#include "../../include/crypto.h"
#include "../../include/chacha20.h"

typedef struct {
    t_chacha20_ctx chacha_ctx;
} t_chacha20_crypto_ctx;

static int chacha20_crypto_init(void *ctx, const uint8_t *key, const uint8_t *nonce, uint64_t counter)
{
    t_chacha20_crypto_ctx *chacha_ctx = (t_chacha20_crypto_ctx *)ctx;

    if (!chacha_ctx || !key || !nonce)
        return (-1);

    chacha20_init(&chacha_ctx->chacha_ctx, key, nonce, counter);
    return (0);
}

static size_t chacha20_crypto_crypt(void *ctx, uint8_t *data, size_t len)
{
    t_chacha20_crypto_ctx *chacha_ctx = (t_chacha20_crypto_ctx *)ctx;

    if (!chacha_ctx || !data)
        return (0);

    return (chacha20_crypt(&chacha_ctx->chacha_ctx, data, len));
}

static int chacha20_crypto_random_key(uint8_t *key)
{
    return (chacha20_random_key(key));
}

static int chacha20_crypto_random_nonce(uint8_t *nonce)
{
    return (chacha20_random_nonce(nonce));
}

const t_crypto_ops g_chacha20_ops = {
    .alg = CRYPTO_ALG_CHACHA20,
    .name = "chacha20",
    .key_size = CHACHA20_KEY_SIZE,
    .nonce_size = CHACHA20_NONCE_SIZE,
    .init = chacha20_crypto_init,
    .crypt = chacha20_crypto_crypt,
    .random_key = chacha20_crypto_random_key,
    .random_nonce = chacha20_crypto_random_nonce
};
