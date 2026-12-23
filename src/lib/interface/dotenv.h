#ifndef GENESIS_INTERFACE_DOTENV_H
# define GENESIS_INTERFACE_DOTENV_H

// Header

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
# include "dotenv/types.h"

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */
	//...

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/**
 * @brief	load the file .env into the programm env
 */
int	dotenv_load(void);

/**
 * @brief	load the file at `path` into the env
 */
int	dotenv_load_file(
	const char *const _path
);

#endif	// GENESIS_INTERFACE_DOTENV_H
