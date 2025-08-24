/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   encryption.h                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: eloevenb <eloevenb@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/08/24 05:26:09 by eloevenb          #+#    #+#             */
/*   Updated: 2025/08/24 05:26:09 by eloevenb         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef ENCRYPTION_H
# define ENCRYPTION_H

# include <stddef.h>

unsigned char *encrypt(const unsigned char *original, const char *key, size_t size);
unsigned char *decrypt(const unsigned char *encrypted, const char *key, size_t size);

#endif