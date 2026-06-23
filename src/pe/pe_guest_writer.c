#include <stdint.h>
#include <stdio.h>

#include "packer_internal.h"
#include "pe_builder.h"
#include "crypto.h"

/* Write and encrypt PE guest to the output file descriptor */
int write_pe_guest(int out_fd,
	const t_stage_info *guest,
	const uint8_t *key,
	const uint8_t *nonce)
{
	t_crypto_state	crypto_state;

	if (crypto_init(&crypto_state, key, nonce) < 0) {
		fprintf(stderr, "Error: Failed to initialize crypto\n");
		return (-1);
	}

	if (crypto_encrypt_stream(out_fd, &crypto_state, guest->data, guest->size) < 0) {
		fprintf(stderr, "Error: Encryption failed\n");
		crypto_cleanup(&crypto_state);
		return (-1);
	}
	crypto_cleanup(&crypto_state);
	return (0);
}