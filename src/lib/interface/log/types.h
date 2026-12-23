/**
 * @author	@Chahalor
 * @file	types.h
 * @brief	Public types for the `interface/log` module.
 *
 * Levels are indices (0 .. GENESIS_LOG_MAX_LEVEL - 1); masks built with
 * GENESIS_LOG_MASK() select levels for sinks and display filtering.
 *
 * @date	30/03/2026
 */

#ifndef GENESIS_INTERFACE_LOG_TYPES_H
# define GENESIS_INTERFACE_LOG_TYPES_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <limits.h>
# include <stdbool.h>
# include <stddef.h>
# include <time.h>

/* -----| Globals   |----- */
	//...

/* -----| Internals |----- */
	//...

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

/**
 * @brief Number of level slots: one bit each in an `unsigned` mask.
 */
# define	GENESIS_LOG_MAX_LEVEL	32

/**
 * @brief Mask selecting one level, combinable with `|`.
 *
 * @code{.c}
 * unsigned errors = GENESIS_LOG_MASK(GENESIS_LOG_ERROR) | GENESIS_LOG_MASK(GENESIS_LOG_WARN);
 * @endcode
 */
# define	GENESIS_LOG_MASK(level)	(1u << (level))

/**
 * @brief Mask selecting every level, custom ones included.
 */
# define	GENESIS_LOG_MASK_ALL	(~0u)

/**
 * @brief Scope depth meaning "nothing to restore": the scope was filtered.
 */
# define	GENESIS_LOG_SCOPE_NONE	UINT_MAX

/* ************************************************************************** */
/*                                 Enums                                      */
/* ************************************************************************** */

/**
 * @brief Builtin log levels.
 *
 * Custom levels use `GENESIS_LOG_CUSTOM + n` (n < GENESIS_LOG_MAX_LEVEL -
 * GENESIS_LOG_CUSTOM) and are named through genesis_log_settings.levels.
 *
 * @enum	e_genesis_log_level
 */
enum e_genesis_log_level
{
	GENESIS_LOG_ERROR = 0,
	GENESIS_LOG_WARN,
	GENESIS_LOG_INFO,
	GENESIS_LOG_DEBUG,
	GENESIS_LOG_CUSTOM,		/**< First free slot for user levels. */
};

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

/* -----| Enums     |----- */

typedef enum e_genesis_log_level	t_genesis_log_level;	// defined above: ISO C has no enum forward reference

/* -----| Structs   |----- */

typedef struct s_genesis_log_location	t_genesis_log_location;
typedef struct s_genesis_log_scope		t_genesis_log_scope;
typedef struct s_genesis_log_writer		t_genesis_log_writer;

/* -----| Callbacks |----- */

/**
 * @brief Dump callback used by genesis_log_dump().
 *
 * Writes `data` line by line through `writer` with genesis_log_wprint(),
 * nesting with genesis_log_wpush() / genesis_log_wpop(). The writer buffers
 * the whole entry; nothing reaches a sink before the callback returns.
 *
 * @param writer	Borrowed writer, valid only during the call.
 * @param data		The `data` pointer given to genesis_log_dump().
 */
typedef void	(*t_genesis_log_dump)(
	t_genesis_log_writer	*writer,
	const void				*data
);

/**
 * @brief Sink callback registered with genesis_log_sink_callback().
 *
 * Receives one rendered entry: every line of a message, scope header or dump,
 * each ending with `\n`, without color sequences. Logging from inside the
 * callback is dropped on that thread, so it cannot recurse.
 *
 * @param context	The `context` pointer given at registration.
 * @param level		Level of the entry.
 * @param entry		Borrowed NUL-terminated text, valid only during the call.
 * @param length	Byte count of `entry`.
 */
typedef void	(*t_genesis_log_sink)(
	void				*context,
	t_genesis_log_level	level,
	const char			*entry,
	size_t				length
);

/* ************************************************************************** */
/*                                 Structs                                    */
/* ************************************************************************** */

/**
 * @brief Source location of a log call, filled by the logging macros.
 */
struct s_genesis_log_location
{
	const char	*func;	/**< Caller function (`__func__`). */
	const char	*file;	/**< Caller file (`__FILE__`). */
	int			line;	/**< Caller line (`__LINE__`). */
};

/**
 * @brief Scope handle returned by genesis_log_scope_begin().
 *
 * Holds the depth to restore on genesis_log_scope_end(), so an unbalanced
 * inner scope cannot shift the indentation of its parent. A timed scope also
 * keeps what its closing line needs.
 */
struct s_genesis_log_scope
{
	unsigned				depth;		/**< Depth before opening, or GENESIS_LOG_SCOPE_NONE. */
	bool					timed;		/**< Log `done in <ms> ms` on close. */
	t_genesis_log_level		level;		/**< Level of the closing line. */
	t_genesis_log_location	location;	/**< Location of the scope header. */
	struct timespec			start;		/**< CLOCK_MONOTONIC at opening. */
};

#endif	// GENESIS_INTERFACE_LOG_TYPES_H
