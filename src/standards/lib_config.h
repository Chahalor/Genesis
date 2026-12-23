// Header

#ifndef GENESIS_STANDARDS_LIB_CONFIG_H
# define GENESIS_STANDARDS_LIB_CONFIG_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
#include <errno.h>

/* -----| Globals   |----- */
	//...

/* -----| Internals |----- */
	//...

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

# ifndef GENESIS_BUFFER_SIZE
#  define GENESIS_BUFFER_SIZE	1024
# endif //!BUFFER_SIZE

# define GENESIS_MEM_BUCKET_SIZE	1021

# define GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE	128

# ifndef GENESIS_MEM_MANAGER_TYPE
#  define GENESIS_MEM_MANAGER_TYPE	1
# endif //!MEM_MANAGER_TYPE

# define GENESIS_NET_MAX_LISTEN			16
# define GENESIS_NET_MAX_RETRY			128
# define GENESIS_NET_DEFAULT_NB_TRY	16

enum e_error_standard	// TODO: remove after checking it compile
{
	error_none = 0,
	error_invalid_arg,
	error_alloc_fail,
	error_invalid_file = ENOENT,
	error_not_implemented,
	error_syscall_fail,
	error_connection_fail
};

/* ************************************************************************** */
/*                                 Configs                                    */
/* ************************************************************************** */

# ifndef GENESIS_INTERFACE_ARGS_USE_JSON
#  define	GENESIS_INTERFACE_ARGS_USE_JSON	1
# endif	// !INTERFACE_ARGS_USE_JSON

#endif	// !GENESIS_STANDARDS_LIB_CONFIG_H