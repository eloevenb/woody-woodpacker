/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   packer_tests.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:30 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 18:02:23 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include "tests.h"
#include "packer.h"


t_test_result test_load_binary()
{
	t_test_result	result;
	t_binary		*binary;
	const char		*path = "hello_world";

	result.name = "Loading binary file";
	binary = load_binary(path);
	result.success = 0;
	if (!binary)
		result.message = "Binary is NULL";
	else if (!binary->mem)
		result.message = "Binary memory is NULL";
	else if (binary->elf_header)
		result.message = "Binary Elf header is not NULL";
	else if (binary->fd < 0)
		result.message = "Binary fd is invalid";
	else
		result.success = 1;
	return (result);
}

t_test_result	test_is_valid_elf64()
{
	t_test_result	result;
	t_binary		*binary;
	const char		*path = "hello_world";

	result.name = "Validate Elf64 Header";
	result.success = 0;
	binary = load_binary(path);
	if (!binary)
	{
		result.message = "Failed to load binary";
		return (result);
	}
	if (!is_valid_elf64(binary))
		result.message = "Binary not recognized as valid Elf64";
	else if (!binary->elf_header)
		result.message = "Elf header is missing from binary struct";
	else
		result.success = 1;
	return (result);
}
