/**
 * stage2_win_decrypt.c - Guest decryption for Windows Stage2 Loader
 *
 * Decrypts guest executable using ChaCha20 cipher.
 */

#include <stdint.h>
#include <stddef.h>
#include "../include/stage_win_internal.h"
#include "../include/chacha20.h"

/* External reference from stage2_win_utils.c */
extern void *ft_memcpy(void *dest, const void *src, size_t n);

/* Decrypt guest using ChaCha20 cipher */
uint8_t *decrypt_guest(uint8_t *encrypted_data, size_t encrypted_size,
                      const uint8_t *key, const uint8_t *nonce,
                      size_t original_size) {
    uint8_t *decrypted = g_VirtualAlloc(NULL, original_size,
                                        MEM_COMMIT | MEM_RESERVE,
                                        PAGE_READWRITE);
    if (!decrypted)
        return NULL;

    ft_memcpy(decrypted, encrypted_data, encrypted_size);

    chacha20(decrypted, encrypted_size, key, nonce, 0);

    return decrypted;
}
