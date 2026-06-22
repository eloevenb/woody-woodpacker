/* ============================================================================
 * Crypto Abstraction Layer - Core Implementation
 *
 * This module implements the high-level crypto API and algorithm registry.
 * New algorithms are registered in the g_crypto_registry table.
 *
 * To add a new algorithm:
 *   1. Implement the t_crypto_ops interface for your algorithm
 *   2. Add an extern declaration for your ops structure
 *   3. Add a pointer to your ops in g_crypto_registry
 *   4. Add the algorithm identifier to crypto_algorithm enum in crypto.h
 * ============================================================================ */

#include <string.h>
#include <stdlib.h>
#include "../../include/crypto.h"
#include "../../include/packer_internal.h"

/* ============================================================================
 * Algorithm Registry
 * ============================================================================ */

/* Forward declarations for algorithm implementations */
extern const t_crypto_ops g_chacha20_ops;

/* Passthrough/no-encryption algorithm (for testing) */
static int passthrough_init(void *ctx, const uint8_t *key, const uint8_t *nonce, uint64_t counter)
{
    (void)ctx;
    (void)key;
    (void)nonce;
    (void)counter;
    return (0);
}

static size_t passthrough_crypt(void *ctx, uint8_t *data, size_t len)
{
    (void)ctx;
    (void)data;
    return (len);
}

static int passthrough_random_key(uint8_t *key)
{
    (void)key;
    return (0);
}

static int passthrough_random_nonce(uint8_t *nonce)
{
    (void)nonce;
    return (0);
}

static const t_crypto_ops g_passthrough_ops = {
    .alg = CRYPTO_ALG_NONE,
    .name = "none",
    .key_size = 0,
    .nonce_size = 0,
    .init = passthrough_init,
    .crypt = passthrough_crypt,
    .random_key = passthrough_random_key,
    .random_nonce = passthrough_random_nonce
};

/* Algorithm registry table - indexed by algorithm identifier */
static const t_crypto_ops *g_crypto_registry[CRYPTO_ALG_COUNT] = {
    [CRYPTO_ALG_CHACHA20] = &g_chacha20_ops,
    [CRYPTO_ALG_NONE]     = &g_passthrough_ops,
};

/* ============================================================================
 * Algorithm Lookup Functions
 * ============================================================================ */

const t_crypto_ops *crypto_get_ops(t_crypto_algorithm alg)
{
    if (alg < 0 || alg >= CRYPTO_ALG_COUNT)
        return (NULL);
    return (g_crypto_registry[alg]);
}

t_crypto_algorithm crypto_alg_by_name(const char *name)
{
    if (!name)
        return (CRYPTO_ALG_COUNT);

    for (int i = 0; i < CRYPTO_ALG_COUNT; i++) {
        const t_crypto_ops *ops = g_crypto_registry[i];
        if (ops && strcasecmp(name, ops->name) == 0)
            return (ops->alg);
    }
    return (CRYPTO_ALG_COUNT);
}

const char *crypto_alg_name(t_crypto_algorithm alg)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (ops)
        return (ops->name);
    return ("UNKNOWN");
}

int crypto_alg_is_valid(t_crypto_algorithm alg)
{
    return (alg >= 0 && alg < CRYPTO_ALG_COUNT && g_crypto_registry[alg] != NULL);
}

/* ============================================================================
 * Streaming Encryption API Implementation
 * ============================================================================ */

/* Context size for each algorithm - must match algorithm-specific ctx structs */
#define CHACHA20_CTX_SIZE   sizeof(void *) /* Actually sizeof(t_chacha20_crypto_ctx) */

static size_t get_context_size(t_crypto_algorithm alg)
{
    switch (alg) {
        case CRYPTO_ALG_CHACHA20:
            /* We'll define t_chacha20_crypto_ctx in chacha20_crypto.c */
            /* For now, return a safe size that covers chacha20 ctx + chunk */
            return (512);
        case CRYPTO_ALG_NONE:
            return (0);
        default:
            return (0);
    }
}

int crypto_init(t_crypto_state *state, t_crypto_algorithm alg,
                const uint8_t *key, const uint8_t *nonce)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops)
        return (-1);

    memset(state, 0, sizeof(t_crypto_state));
    state->alg = alg;
    state->ops = ops;

    /* Allocate algorithm-specific context if needed */
    size_t ctx_size = get_context_size(alg);
    if (ctx_size > 0) {
        state->ctx = malloc(ctx_size);
        if (!state->ctx)
            return (-1);
        memset(state->ctx, 0, ctx_size);
    }

    /* Initialize the algorithm context */
    if (ops->init && ops->init(state->ctx, key, nonce, 0) < 0) {
        free(state->ctx);
        state->ctx = NULL;
        return (-1);
    }

    return (0);
}

void crypto_cleanup(t_crypto_state *state)
{
    if (state && state->ctx) {
        free(state->ctx);
        state->ctx = NULL;
    }
}

int crypto_encrypt_stream(int fd, t_crypto_state *state,
                          const uint8_t *data, size_t size)
{
    size_t remaining = size;
    size_t offset = 0;

    while (remaining > 0) {
        /* Determine chunk size */
        size_t to_encrypt = remaining > CRYPTO_CHUNK_SIZE
            ? CRYPTO_CHUNK_SIZE
            : remaining;

        /* Copy to local buffer */
        memcpy(state->chunk, data + offset, to_encrypt);

        /* Encrypt this chunk */
        state->ops->crypt(state->ctx, state->chunk, to_encrypt);

        /* Write encrypted chunk */
        if (writer_write_all(fd, state->chunk, to_encrypt) < 0)
            return (-1);

        offset += to_encrypt;
        remaining -= to_encrypt;
    }

    return (0);
}

/* ============================================================================
 * One-Shot Decryption API Implementation
 * ============================================================================ */

void crypto_decrypt(uint8_t *data, size_t len, t_crypto_algorithm alg,
                    const uint8_t *key, const uint8_t *nonce, uint64_t counter)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops || !ops->init || !ops->crypt)
        return;

    /* Allocate temporary context on stack or heap depending on size */
    size_t ctx_size = get_context_size(alg);
    if (ctx_size == 0) {
        /* No context needed (passthrough) */
        return;
    }

    /* Use alloca for small contexts, malloc for larger ones
     * Since alloca is non-standard, we'll use a fixed-size buffer for common
     * algorithms and malloc for anything larger */
    void *ctx;
    uint8_t stack_ctx[512];

    if (ctx_size <= sizeof(stack_ctx)) {
        ctx = stack_ctx;
    } else {
        ctx = malloc(ctx_size);
        if (!ctx)
            return;
    }

    memset(ctx, 0, ctx_size);

    if (ops->init(ctx, key, nonce, counter) == 0) {
        ops->crypt(ctx, data, len);
    }

    if (ctx != stack_ctx)
        free(ctx);
}

/* ============================================================================
 * Key/Nonce Generation API Implementation
 * ============================================================================ */

int crypto_random_key(t_crypto_algorithm alg, uint8_t *key)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops || !ops->random_key)
        return (-1);
    return (ops->random_key(key));
}

int crypto_random_nonce(t_crypto_algorithm alg, uint8_t *nonce)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops || !ops->random_nonce)
        return (-1);
    return (ops->random_nonce(nonce));
}

size_t crypto_key_size(t_crypto_algorithm alg)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops)
        return (0);
    return (ops->key_size);
}

size_t crypto_nonce_size(t_crypto_algorithm alg)
{
    const t_crypto_ops *ops = crypto_get_ops(alg);
    if (!ops)
        return (0);
    return (ops->nonce_size);
}
