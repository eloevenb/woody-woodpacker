#include "chacha20.h"
#include <stddef.h>
#include <stdint.h>

/* Only include Linux syscall header on non-Windows builds */
#ifndef __MINGW32__
# include "syscall.h"
#endif

/* RFC 8439 - ChaCha20 implementation
 * https://tools.ietf.org/html/rfc8439
 *
 * State layout (16 x 32-bit words):
 *  0: "expa"   | Constants
 *  1: "nd 3"   |
 *  2: "2-by"   |
 *  3: "te k"   |
 *  4-11: Key   | 8 words = 256 bits
 *  12: Counter | 32-bit block counter
 *  13-15: Nonce| 3 words = 96 bits
 */

static const uint32_t chacha20_constants[4] = {
    0x61707865, /* "expa" little-endian */
    0x3320646e, /* "nd 3" */
    0x79622d32, /* "2-by" */
    0x6b206574  /* "te k" */
};

#define ROTL32(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

/* Quarter round as defined in RFC 8439 */
#define QR(a, b, c, d)                    \
    do {                                  \
        a += b; d ^= a; d = ROTL32(d, 16); \
        c += d; b ^= c; b = ROTL32(b, 12); \
        a += b; d ^= a; d = ROTL32(d, 8);  \
        c += d; b ^= c; b = ROTL32(b, 7);  \
    } while (0)

/* One round: column rounds + diagonal rounds */
static void chacha20_block_round(uint32_t state[16])
{
    /* Column rounds */
    QR(state[0], state[4], state[8],  state[12]);
    QR(state[1], state[5], state[9],  state[13]);
    QR(state[2], state[6], state[10], state[14]);
    QR(state[3], state[7], state[11], state[15]);

    /* Diagonal rounds */
    QR(state[0], state[5], state[10], state[15]);
    QR(state[1], state[6], state[11], state[12]);
    QR(state[2], state[7], state[8],  state[13]);
    QR(state[3], state[4], state[9],  state[14]);
}

/* Generate one block of keystream */
static void chacha20_block(uint32_t state[16], uint8_t keystream[64])
{
    uint32_t working[16];
    size_t i;

    /* Copy state to working state */
    for (i = 0; i < 16; i++)
        working[i] = state[i];

    /* 20 rounds = 10 double rounds */
    for (i = 0; i < CHACHA20_ROUNDS / 2; i++)
        chacha20_block_round(working);

    /* Add original state to working state */
    for (i = 0; i < 16; i++)
        working[i] += state[i];

    /* Serialize to bytes (little-endian) */
    for (i = 0; i < 16; i++) {
        keystream[i * 4 + 0] = (uint8_t)(working[i] & 0xff);
        keystream[i * 4 + 1] = (uint8_t)((working[i] >> 8) & 0xff);
        keystream[i * 4 + 2] = (uint8_t)((working[i] >> 16) & 0xff);
        keystream[i * 4 + 3] = (uint8_t)((working[i] >> 24) & 0xff);
    }
}

/* Load 32-bit little-endian word from bytes */
static uint32_t load32_le(const uint8_t *p)
{
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

void chacha20_init(t_chacha20_ctx *ctx, const uint8_t *key,
                   const uint8_t *nonce, uint64_t counter)
{
    size_t i;

    /* Initialize constants */
    for (i = 0; i < 4; i++)
        ctx->state[i] = chacha20_constants[i];

    /* Key (8 words, 32 bytes) */
    for (i = 0; i < 8; i++)
        ctx->state[4 + i] = load32_le(key + i * 4);

    /* Block counter (32-bit at position 12 per RFC 8439) */
    ctx->state[12] = (uint32_t)(counter & 0xffffffff);

    /* Nonce (96 bits = 3 words at positions 13, 14, 15) */
    ctx->state[13] = load32_le(nonce + 0);
    ctx->state[14] = load32_le(nonce + 4);
    ctx->state[15] = load32_le(nonce + 8);

    ctx->keystream_pos = CHACHA20_BLOCK_SIZE; /* Force block generation */
}

/* Increment 32-bit counter at position 12
 * RFC 8439 specifies a 32-bit counter, giving 256GB of data per key/nonce
 * If overflow occurs, behavior is undefined per spec - we just wrap
 */
static void chacha20_counter_inc(t_chacha20_ctx *ctx)
{
    ctx->state[12]++;
}

size_t chacha20_crypt(t_chacha20_ctx *ctx, uint8_t *data, size_t len)
{
    size_t i;

    for (i = 0; i < len; i++) {
        /* Generate new keystream block if needed */
        if (ctx->keystream_pos >= CHACHA20_BLOCK_SIZE) {
            chacha20_block(ctx->state, ctx->keystream);
            chacha20_counter_inc(ctx);
            ctx->keystream_pos = 0;
        }

        /* XOR with keystream */
        data[i] ^= ctx->keystream[ctx->keystream_pos++];
    }

    return (len);
}

void chacha20(uint8_t *data, size_t len, const uint8_t *key,
              const uint8_t *nonce, uint64_t counter)
{
    t_chacha20_ctx ctx;
    chacha20_init(&ctx, key, nonce, counter);
    chacha20_crypt(&ctx, data, len);
}

/* Simple entropy source: try rdrand, fall back to /dev/urandom (Linux only)
 * Windows builds use different crypto APIs
 */
#ifndef __MINGW32__
static int get_random_bytes(uint8_t *buf, size_t len)
{
    int fd;
    long n;
    size_t total = 0;

    /* Try RDRAND first (x86_64 only) */
#if defined(__x86_64__)
    unsigned char success;
    uint32_t rand_val;
    size_t i;

    for (i = 0; i < len; i++) {
        __asm__ volatile (
            "rdrand %0; setc %1"
            : "=r" (rand_val), "=qm" (success)
            :
            : "cc"
        );
        if (success) {
            buf[i] = (uint8_t)rand_val;
            total++;
        } else {
            break;
        }
    }

    if (total == len)
        return (0);
#endif

    /* Fallback to /dev/urandom */
    fd = sys_open("/dev/urandom", O_RDONLY, 0);
    if (fd < 0)
        return (-1);

    while (total < len) {
        n = sys_read(fd, buf + total, len - total);
        if (n <= 0) {
            sys_close(fd);
            return (-1);
        }
        total += n;
    }

    sys_close(fd);
    return (0);
}

int chacha20_random_key(uint8_t *key)
{
    return (get_random_bytes(key, CHACHA20_KEY_SIZE));
}

int chacha20_random_nonce(uint8_t *nonce)
{
    return (get_random_bytes(nonce, CHACHA20_NONCE_SIZE));
}
#else /* __MINGW32__ - Windows stub implementations */
/* Windows loaders don't use random key generation from this file */
int chacha20_random_key(uint8_t *key)
{
    (void)key;
    return (-1);  /* Not implemented for Windows build */
}

int chacha20_random_nonce(uint8_t *nonce)
{
    (void)nonce;
    return (-1);  /* Not implemented for Windows build */
}
#endif /* __MINGW32__ */
