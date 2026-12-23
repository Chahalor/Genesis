#ifndef GENESIS_INTERFACE_DOTENV_INTERNAL_DOTENV_H
# define GENESIS_INTERFACE_DOTENV_INTERNAL_DOTENV_H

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
#include "genesis/interface/dotenv/settings.h"
# include "./_types.h"
#include "genesis/interface/dotenv.h"

/* -----| Modules   |----- */
#include "genesis/memory.h"

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

# define	_NEEDLE_MAX_LEN	128
# define	SETTINGS		genesis_dotenv_settings

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

t_interface_dotenv_error	_dotenv_load_file(
	const char	*const	_path
);

#endif	// GENESIS_INTERFACE_DOTENV_INTERNAL_DOTENV_H
