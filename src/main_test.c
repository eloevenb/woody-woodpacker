/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main_test.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:22 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 18:02:59 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include "tests.h"
#include "encryption.h"
#include "constants.h"

t_test_result (*test_functions[])(void) = {
	test_encryption,
	test_load_binary,
	test_is_valid_elf64
};


int main(int argc, char *argv[])
{
	size_t nb_functions = sizeof(test_functions) / sizeof(test_functions[0]);
	(void) argc;
	(void) argv;
	for (size_t i = 0; i < nb_functions; i++)
	{
		t_test_result result = test_functions[i]();
		if (!result.success)
			printf(ANSI_COLOR_RED "Test %s - KO :\n%s" ANSI_COLOR_RESET, result.name, result.message);
		else
			printf(ANSI_COLOR_GREEN "Test %s - OK\n" ANSI_COLOR_RESET, result.name);
	}
	return (0);
}