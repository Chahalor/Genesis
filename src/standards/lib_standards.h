// Header

#ifndef GENESIS_STANDARDS_LIB_STANDARDS_H
# define GENESIS_STANDARDS_LIB_STANDARDS_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stdbool.h>
# include <stdio.h>

/* -----| Globals   |----- */
# include "lib_config.h"
// # include "standards.h"

/* -----| Internals |----- */
	//...

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

# ifndef GENESIS_LIKELY
#  define GENESIS_LIKELY(_expr)		__builtin_expect((!!(_expr)), 1)	/* this is likely to appen    */
#  define GENESIS_UNLIKELY(_expr)	__builtin_expect((!!(_expr)), 0)	/* this is unlikely to appen */
# endif

# define GENESIS_ERROR(val) (-(val))

/* ************************************************************************** */
/*                                 Inlines                                    */
/* ************************************************************************** */
	//...

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */
	//...

#endif	// !GENESIS_STANDARDS_LIB_STANDARDS_H