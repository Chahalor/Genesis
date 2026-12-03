/**
 * @file _error.h
 * @brief Private error dispatch for the lib error module.
 * @details Used only by the public genesis_strerror() wrapper.
 */
#ifndef GENESIS_LIB_INTERNAL_ERROR_H
# define GENESIS_LIB_INTERNAL_ERROR_H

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
 * @brief Validate the descriptor and call its describe callback.
 * @details Returns the static fallback without calling describe when the
 * descriptor, its name or its callback is NULL.
 */
const char	*_genesis_strerror(
	const t_genesis_error_module	*const	module,
	const int								code
);

#endif	// GENESIS_LIB_INTERNAL_ERROR_H
