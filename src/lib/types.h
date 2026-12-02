/**
 * 
*/
#ifndef GENESIS_TYPES_H
# define GENESIS_TYPES_H
# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
	//...

/* -----| Globals   |----- */
# include "lib_config.h"
# include "lib_standards.h"

/* -----| Internals |----- */
# include "types/uuid.h"

/* -----| Modules   |----- */
# include "processor/processor.h"

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

# define	Array(type)			struct {type	*data; size_t	length;	size_t	capacity;}
# define	List(type, name)	type	*name; size_t	name##_length;	size_t	name##_capacity;

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

typedef struct
{
	uint64_t	*words;
	size_t		word_count;
}	Bitset;

#endif	// GENESIS_TYPES_H
