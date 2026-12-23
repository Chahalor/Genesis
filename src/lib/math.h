/**
 * 
*/
#ifndef GENESIS_MATH_H
# define GENESIS_MATH_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
	//...

/* -----| Globals   |----- */
# include "genesis/standards/lib_config.h"
# include "genesis/standards/lib_standards.h"

/* -----| Internals |----- */
# include "math/types.h"

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

#define MIN(array, T, size)						\
({												\
	T __array_min = ((T *)(array))[0];			\
	for (size_t __i = 1; __i < (size); ++__i)	\
	{											\
		if (((T *)(array))[__i] < __array_min)	\
			__array_min = ((T *)(array))[__i];	\
	}											\
	__array_min;								\
})

/* ************************************************************************** */
/*                                 Inlines                                    */
/* ************************************************************************** */

static inline int	min(
	const int _val1,
	const int _val2
)
{
	return (_val1 < _val2
			? _val1
			: _val2
		);
}

static inline int	max(
	const int _val1,
	const int _val2
)
{
	return (_val1 > _val2
			? _val1
			: _val2
		);
}

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */
	//...

#endif	// GENESIS_MATH_H
