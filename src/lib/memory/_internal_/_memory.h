#ifndef GENESIS_MEMORY_INTERNAL_MEMORY_H
# define GENESIS_MEMORY_INTERNAL_MEMORY_H

// Header

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
#include <stdlib.h>

/* -----| Globals   |----- */
# include "genesis/standards/lib_config.h"
# include "genesis/standards/lib_standards.h"

/* -----| Internals |----- */
# include "_types.h"
# include "genesis/memory.h"

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */
	//...

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/* -----| rb tree |----- */

#if GENESIS_MEM_MANAGER_TYPE == 1

rb_tree	*mem_rb_init_(void);

rb_node	*mem_rb_create_node_(
			rb_tree *T,
			size_t size
			);

void	mem_rb_insert_(
			rb_tree *T,
			rb_node *z
			);

rb_node	*mem_rb_search_(
			rb_tree *T,
			void *key
			);

void	mem_rb_delete_(
			rb_tree *T,
			rb_node *z,
			const int _free
			);

#endif

void	*mem_manager_(
	const int	_access,
	const void	*ptr,
	size_t		size
);

t_mem_manager	*mem_manager_instance_(void);
size_t			mem_manager_size_(const void *ptr);
void			mem_arena_release_all_(t_mem_manager *manager);
MEM_ARENA		*mem_arena_new_(void);
void			mem_arena_free_(MEM_ARENA *arena);
void			mem_arena_reset_(MEM_ARENA *arena);
void			*mem_arena_alloc_(MEM_ARENA *arena, size_t size);
void			*mem_arena_dup_(MEM_ARENA *arena, void *ptr, ssize_t size);
t_arena_mark	mem_arena_mark_(MEM_ARENA *arena);
void			mem_arena_rewind_(MEM_ARENA *arena, t_arena_mark mark);
void			mem_arena_trim_(MEM_ARENA *arena);

#endif	// GENESIS_MEMORY_INTERNAL_MEMORY_H
