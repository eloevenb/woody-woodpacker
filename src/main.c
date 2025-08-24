/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:25 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 05:53:02 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "encryption.h"
#include "packer.h"

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <input_binary> [output_binary]\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char *input_path = argv[1];
    char output_path[512];
    
    if (argc >= 3) {
        strncpy(output_path, argv[2], sizeof(output_path) - 1);
        output_path[sizeof(output_path) - 1] = '\0';
    } else {
        snprintf(output_path, sizeof(output_path), "%s.woody", input_path);
    }

    printf("Woody Woodpacker - Binary Packer\n");
    printf("==================================\n");
    
    if (pack_binary(input_path, output_path) == 0) {
        printf("\nPacking completed successfully!\n");
        printf("Input:  %s\n", input_path);
        printf("Output: %s\n", output_path);
        return EXIT_SUCCESS;
    } else {
        fprintf(stderr, "\nPacking failed!\n");
        return EXIT_FAILURE;
    }
}