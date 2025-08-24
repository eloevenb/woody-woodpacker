/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   encryption_tests.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:15 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 05:26:16 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include "encryption.h"
#include "tests.h"


size_t	min(size_t a, size_t b)
{
	if (a < b)
		return (a);
	return (b);
}

t_test_result test_encryption()
{
	const char *original = "[TestEncryption]123";
	const char *key = "8EOz4jKsFmOqQAc6QKuNfL2LHny09lzi";	// Key must be 32 bytes (256 bits)
	size_t		length = 16;
	size_t		encrypted_length = 16;
	t_test_result result = {0};
	result.name = "Encryption";

	// Encrypted function should have a size argument so that we can have null bytes
	unsigned char *encrypted = encrypt((const unsigned char *) original, key, length);
	if (!encrypted)
	{
		result.success = 0;
		result.message = "encrypt function returned NULL.";
		return (result);
	}
	unsigned char *decrypted = decrypt((const unsigned char *) encrypted, key, encrypted_length);
	if (!decrypted)
	{
		result.success = 0;
		result.message = "decrypt function returned NULL.";
		return (result);
	}
	for (size_t i = 0; i < length; i++)
	{
		if (original[i] != decrypted[i])
		{
			result.success = 0;
			fprintf(stderr, "Original char : \"%c\" Decrypted char : \"%c\"\n", original[i], decrypted[i]);
			result.message = "encryption / decryption failed";
			return result;
		}
	}
	free(encrypted);
	free(decrypted);
	result.success = 1;
	result.message = NULL;
	return (result);
}

// Generate random key exactly like the packer does
void generate_random_key(char *key) {
    srand(time(NULL));
    for (int i = 0; i < 32; i++) {
        key[i] = rand() % 256;
    }
}

t_test_result test_packer_flow_encryption()
{
	t_test_result result = {0};
	result.name = "Packer Flow Encryption";
	
	// Step 1: Read test_binary exactly like packer does
	int fd = open("test_binary", O_RDONLY);
	if (fd < 0) {
		result.success = 0;
		result.message = "Failed to open test_binary";
		return result;
	}
	
	struct stat st;
	if (fstat(fd, &st) < 0) {
		close(fd);
		result.success = 0;
		result.message = "Failed to stat test_binary";
		return result;
	}
	
	unsigned char *original_data = malloc(st.st_size);
	if (read(fd, original_data, st.st_size) != st.st_size) {
		close(fd);
		free(original_data);
		result.success = 0;
		result.message = "Failed to read test_binary";
		return result;
	}
	close(fd);
	
	// Step 2: Generate random key exactly like packer
	char random_key[32];
	generate_random_key(random_key);
	
	printf("  Generated random key for packer flow test\n");
	
	// Step 3: Encrypt using the same function as packer
	unsigned char *encrypted_data = encrypt(original_data, random_key, st.st_size);
	if (!encrypted_data) {
		free(original_data);
		result.success = 0;
		result.message = "Encryption failed with random key";
		return result;
	}
	
	size_t encrypted_size = ((st.st_size + 7) / 8) * 8;
	
	// Step 4: Decrypt using the same function as stub
	unsigned char *decrypted_data = decrypt(encrypted_data, random_key, encrypted_size);
	if (!decrypted_data) {
		free(original_data);
		free(encrypted_data);
		result.success = 0;
		result.message = "Decryption failed with random key";
		return result;
	}
	
	// Step 5: Verify the roundtrip
	if (memcmp(original_data, decrypted_data, st.st_size) == 0) {
		printf("  SUCCESS: Binary encryption/decryption works with random key!\n");
		
		// Verify ELF header is intact
		if (st.st_size >= 4 && 
		    decrypted_data[0] == 0x7f && decrypted_data[1] == 'E' && 
		    decrypted_data[2] == 'L' && decrypted_data[3] == 'F') {
			printf("  ELF header intact after decryption\n");
			result.success = 1;
			result.message = NULL;
		} else {
			result.success = 0;
			result.message = "ELF header corrupted after decryption";
		}
	} else {
		result.success = 0;
		result.message = "Binary data corruption detected in packer flow";
		
		// Find first difference for debugging
		for (long i = 0; i < st.st_size; i++) {
			if (original_data[i] != decrypted_data[i]) {
				printf("  First difference at byte %ld: orig=%02x, decr=%02x\n", 
				       i, original_data[i], decrypted_data[i]);
				break;
			}
		}
	}
	
	free(original_data);
	free(encrypted_data);
	free(decrypted_data);
	return result;
}