/**
 * @file _log.h
 * @brief Internal logging pipeline API for `interface/log`.
 *
 * Declarations in this file are private to the module implementation.
 */

#ifndef	GENESIS_INTERFACE_LOG_INTERNAL_LOG_H
# define GENESIS_INTERFACE_LOG_INTERNAL_LOG_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stdarg.h>

/* -----| Globals   |----- */
# include "genesis/standards/lib_config.h"
# include "genesis/standards/lib_standards.h"

/* -----| Internals |----- */
# include "_types.h"
# include "genesis/interface/log.h"

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

# ifndef GENESIS_INTERFACE_LOG_DEFAULT_FORMAT_
#  define	GENESIS_INTERFACE_LOG_DEFAULT_FORMAT_	"[%{TIME}] %{COLOR}%{LEVEL}%{RESET} - %{TREE}%{MSG}"
# endif

/* ************************************************************************** */
/*                                 Globals                                    */
/* ************************************************************************** */

/** @brief Module state; see the synchronization notes of log.h. */
extern t_log_state	_log_state;

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/* -----| Layout    |----- */

/**
 * @brief Compile `format` for one level and color variant.
 *
 * @return 0, EINVAL for an unknown or malformed element, or ENOMEM.
 * `layout` is untouched on failure.
 */
int	_log_layout_compile(
	t_log_layout	*layout,
	const char		*format,
	const char		*name,
	const char		*color,
	unsigned		level
);

/** @brief Release a compiled layout; safe on a zeroed one. */
void	_log_layout_free(
	t_log_layout	*layout
);

/**
 * @brief Apply the settings once if they never were.
 *
 * shortcut: not guarded against two threads logging first at the same time;
 * call genesis_log_settings.apply() before starting threads.
 */
int	_log_ready(void);

/** @brief Release the compiled layouts; the next log applies again. */
void	_log_settings_release(void);

/* -----| Buffer    |----- */

/** @brief Append `length` bytes; on failure sets buf->error. */
void	_log_buf_append(
	t_log_buf	*buf,
	const char	*bytes,
	size_t		length
);

/** @brief Append a genesis_format() rendering of `format`. */
void	_log_buf_vformat(
	t_log_buf	*buf,
	const char	*format,
	va_list		args
);

/** @brief Release heap storage of `buf`. */
void	_log_buf_free(
	t_log_buf	*buf
);

/* -----| Emit      |----- */

/** @brief Current scope depth of the calling thread. */
unsigned	*_log_depth(void);

/** @brief Calling thread flag: the next entry closes a scope (└── ). */
bool	*_log_last(void);

/**
 * @brief Format the message, then render and write it to every sink.
 *
 * @param suffix	Appended after the message when non-NULL.
 *
 * @return 0, ENOMEM / EINVAL / EOVERFLOW from formatting, or the errno of
 * the first failed write.
 */
int	_log_emit(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	int						error,
	const char				*suffix,
	const char				*format,
	va_list					args
);

/** @brief Render and write an already formatted message. */
int	_log_emit_record(
	t_log_record	*record
);

/** @brief Whether `level` passes display and reaches at least one sink. */
bool	_log_wanted(
	t_genesis_log_level	level
);

/* -----| Helpers   |----- */

/**
 * @brief Return the symbolic name of an errno value (`"EINVAL"`).
 *
 * @return Static name, or NULL when unknown: print the number instead.
 */
const char	*_log_errno_name(
	int	error
);

/** @brief Kernel thread id of the caller (process id where unavailable). */
long	_log_thread_id(void);

#endif	// GENESIS_INTERFACE_LOG_INTERNAL_LOG_H
