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
# include <pthread.h>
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

/**
 * @brief Serializes sink writes, the history and live lines. Functions
 * marked "lock held" expect the caller to own it.
 */
extern pthread_mutex_t	_log_lock;

/* _log_write() targets. */
# define	LOG_TO_TTY		1u	/**< Terminal fd sinks. */
# define	LOG_TO_OTHER	2u	/**< Non-terminal fd sinks and callbacks. */
# define	LOG_ALL_LEVELS	4u	/**< Ignore the sink level masks. */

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

/** @brief Fill a record for a message, at the thread's depth and now. */
void	_log_record_init(
	t_log_record			*record,
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	int						error,
	const char				*msg,
	size_t					msg_length
);

/**
 * @brief Record (history) and write (sinks) an already formatted entry.
 * Takes the lock.
 */
int	_log_emit_record(
	const t_log_record	*record
);

/**
 * @brief Write `record` to the sinks `flags` selects (lock held).
 *
 * Terminal sinks holding a live region get it erased before the entry and
 * drawn again after it. A NULL record only redraws the live regions.
 */
int	_log_write(
	const t_log_record	*record,
	unsigned			flags
);

/** @brief Render one entry with `layout` (see _render.c). */
void	_log_render(
	t_log_buf			*out,
	const t_log_layout	*layout,
	const t_log_record	*record,
	bool				fancy
);

/** @brief Whether `level` passes display and reaches at least one sink. */
bool	_log_shown(
	t_genesis_log_level	level
);

/** @brief Whether `level` goes to the history. */
bool	_log_kept(
	t_genesis_log_level	level
);

/** @brief _log_shown() or _log_kept(): the entry must be built. */
bool	_log_wanted(
	t_genesis_log_level	level
);

/** @brief Calling thread flag, set while a callback sink runs. */
bool	*_log_in_sink(void);

/* -----| History   |----- */

/** @brief Copy `record` into the history ring (lock held). */
void	_log_history_push(
	const t_log_record	*record
);

/**
 * @brief Give the ring `capacity` entries, dropping the recorded ones
 * (lock held).
 *
 * @return 0 or ENOMEM; the ring is unchanged on failure.
 */
int	_log_history_resize(
	size_t	capacity
);

/* -----| Live      |----- */

/** @brief Append the sequence erasing the live region of `sink` (lock held). */
void	_log_live_erase(
	t_log_buf			*out,
	const t_log_sinkd	*sink
);

/** @brief Append the live region of `sink` and record its row count (lock held). */
void	_log_live_draw(
	t_log_buf	*out,
	t_log_sinkd	*sink
);

/** @brief Release every live line (lock held). */
void	_log_live_release(void);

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
