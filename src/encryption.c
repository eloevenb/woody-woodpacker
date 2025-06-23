#include "encryption.h"
#include "packer_errors.h"


// Simple XOR encryption (temporary solution, will be replaced with a more secure method later)
int encrypt_segment(unsigned char *segment, size_t size, unsigned char encryption_key) {
	if (!segment || size == 0) {
		return E_INVALID_ARGUMENTS;
	}

	for (size_t i = 0; i < size; i++) {
		segment[i] ^= encryption_key;
	}

	return OK;
}