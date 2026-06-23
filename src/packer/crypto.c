/*
 * Crypto Module - ChaCha20 Stream Encryption Implementation
 */

#include <string.h>
#include "../../include/crypto.h"
#include "../../include/chacha20.h"
#include "../../include/packer_internal.h"
#include "../../include/libft.h"

int	crypto_init(t_crypto_state *state, const uint8_t *key, const uint8_t *nonce)
{
	if (!state || !key || !nonce)
		return (-1);
	ft_bzero(state, sizeof(t_crypto_state));
	chacha20_init((t_chacha20_ctx *)state, key, nonce, 0);
	return (0);
}

void	crypto_cleanup(t_crypto_state *state)
{
	(void)state;
}

int	crypto_encrypt_stream(int fd, t_crypto_state *state,
		const uint8_t *data, size_t size)
{
	size_t	remaining;
	size_t	offset;
	size_t	to_encrypt;

	remaining = size;
	offset = 0;
	while (remaining > 0)
	{
		if (remaining > CRYPTO_CHUNK_SIZE)
			to_encrypt = CRYPTO_CHUNK_SIZE;
		else
			to_encrypt = remaining;
		ft_memcpy(state->chunk, data + offset, to_encrypt);
		chacha20_crypt((t_chacha20_ctx *)state, state->chunk, to_encrypt);
		if (writer_write_all(fd, state->chunk, to_encrypt) < 0)
			return (-1);
		offset += to_encrypt;
		remaining -= to_encrypt;
	}
	return (0);
}
