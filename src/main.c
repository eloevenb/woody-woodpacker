#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "parse_headers.h"
#include "packer_data.h"
#include "packer_errors.h"

int main(int argc, char *argv[]) {
	t_packer_data	packer_data;

	if (argc < 2) {
		fprintf(stderr, "Usage: %s <file>\n", argv[0]);
		return EXIT_FAILURE;
	}

	packer_data.mapped_data = NULL;
	packer_data.elf_headers = NULL;
	packer_data.program_headers = NULL;
	packer_data.sb = (struct stat){0};
	packer_data.fd = open(argv[1], O_RDONLY);
	if (packer_data.fd < 0) {
		perror("open");
		return EXIT_FAILURE;
	}

	if (fstat(packer_data.fd, &packer_data.sb) < 0) {
		perror("fstat");
		close(packer_data.fd);
		return EXIT_FAILURE;
	}

	void *mapped_data = mmap(NULL, packer_data.sb.st_size, PROT_READ, MAP_PRIVATE, packer_data.fd, 0);
	if (mapped_data == MAP_FAILED) {
		perror("mmap");
		close(packer_data.fd);
		return EXIT_FAILURE;
	}
	packer_data.mapped_data = mapped_data;
	
	if ((size_t) packer_data.sb.st_size < sizeof(Elf64_Ehdr)) {
		fprintf(stderr, "File too small to be a valid ELF file\n");
		munmap(mapped_data, packer_data.sb.st_size);
		close(packer_data.fd);
		return EXIT_FAILURE;
	}

	if (parse_headers(&packer_data) != OK) {
		fprintf(stderr, "Failed to parse ELF headers\n");
		munmap(mapped_data, packer_data.sb.st_size);
		close(packer_data.fd);
		return EXIT_FAILURE;
	}

	print_elf_headers(packer_data.elf_headers);
	print_program_headers(packer_data.program_headers);
	// Here you would typically parse the ELF headers and do something with them.
	// For demonstration purposes, we will just print the size of the mapped data.
	printf("Mapped data size: %ld bytes\n", packer_data.sb.st_size);

	munmap(mapped_data, packer_data.sb.st_size);
	close(packer_data.fd);
	return EXIT_SUCCESS;
}