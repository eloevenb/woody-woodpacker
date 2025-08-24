/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   tests.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:01 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 18:02:30 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef TEST_RESULT_H
# define TEST_RESULT_H


typedef struct	s_test_result {
	int			success;
	const char *name;
	const char *message;
}				t_test_result;

t_test_result	test_encryption();
t_test_result	test_load_binary();
t_test_result	test_is_valid_elf64();

#endif