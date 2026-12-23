/**
 * @file lib_error.h
 * @brief Fixed Genesis error convention shared by the implementation and
 * by programs using Genesis.
 * @details Status-returning functions return 0 on success, a positive
 * standard errno value for system errors, or the negation of a module enum
 * value for module-specific errors. Each module exports one constant
 * t_genesis_error_module descriptor; genesis_strerror() in lib dispatches
 * through it. Header only: no implementation lives in standards.
 */
#ifndef GENESIS_STANDARDS_LIB_ERROR_H
# define GENESIS_STANDARDS_LIB_ERROR_H

# pragma once

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

typedef struct s_genesis_error_module	t_genesis_error_module;

/* ************************************************************************** */
/*                                 Structs                                    */
/* ************************************************************************** */

/**
 * @brief Stable module descriptor for error message dispatch.
 * @details name and describe must be non-NULL. describe accepts 0, a
 * positive errno or a negative module code and returns a borrowed message.
 * The descriptor must outlive calls that use it; modules normally export
 * one constant descriptor.
 */
struct s_genesis_error_module
{
	const char	*name;
	const char	*(*describe)(
		int	code
	);
};

#endif	// GENESIS_STANDARDS_LIB_ERROR_H
