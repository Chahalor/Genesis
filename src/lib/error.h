/**
 * @file error.h
 * @brief Public Genesis error message dispatch.
 * @details Scope: lib. Translates a status code through the descriptor a
 * module exports (see lib_error.h in standards for the convention).
 */
#ifndef GENESIS_LIB_ERROR_H
# define GENESIS_LIB_ERROR_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Globals   |----- */
# include "genesis/standards/lib_error.h"

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/**
 * @brief Describe a status code through its module's descriptor.
 * @param module Module descriptor. NULL, or a descriptor whose name or
 * describe is NULL, is invalid.
 * @param code Any int, forwarded unchanged to module->describe.
 * @return The borrowed message returned by module->describe, or the static
 * string "Unknown Genesis module" for an invalid descriptor. Never free it.
 * @details No state is modified and errno is not set.
 * @par Example
 * @code{.c}
 * int status = genesis_uuid_read_set(&id, text);
 * if (status != 0)
 *     fprintf(stderr, "%s\n",
 *         genesis_strerror(&genesis_uuid_error_module, status));
 * @endcode
 */
const char	*genesis_strerror(
	const t_genesis_error_module	*const	module,
	const int								code
);

#endif	// GENESIS_LIB_ERROR_H
