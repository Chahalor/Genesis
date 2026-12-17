/**
 * @file live.h
 * @brief Live log lines for `interface/log`, updated in place like the
 * progress lines of `docker pull`.
 *
 * Each live line owns one row of a region kept at the bottom of every
 * terminal sink. Updating a line redraws that row only; a regular log
 * written while live lines exist is printed above the region, which is then
 * drawn again below it. Ending a line removes its row and writes its final
 * text as a regular entry.
 *
 * Non-terminal sinks (files, pipes, callbacks) never see the updates: they
 * receive the opening text of a line when it begins and its final text when
 * it ends, as two regular entries.
 *
 * Rows are cut to the terminal width, so each one stays on a single screen
 * line; lines beyond the terminal height are counted on a last row
 * (`… N more`) instead of being drawn. Live rows use the layout of their
 * level, without tree prefix; the final entry gets the scope depth that was
 * current when the line began.
 *
 * Unlike the rest of the module, these functions are thread-safe: several
 * threads may own and update lines at once. While at least one live line
 * exists, regular logging is serialized with them.
 *
 * @author	@Chahalor
 * @date	17/12/2026
 */

#ifndef GENESIS_INTERFACE_LOG_LIVE_H
# define GENESIS_INTERFACE_LOG_LIVE_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stdarg.h>

/* -----| Modules   |----- */
# include "genesis/interface/log.h"

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

/**
 * @brief Opaque live line, owned by the module from begin to end.
 *
 * A NULL handle is valid everywhere and does nothing: it is what a filtered
 * or compiled-out line gets.
 */
typedef struct s_genesis_log_live	t_genesis_log_live;

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

/**
 * @brief Begin a live line at the call site and store its handle in `*line`.
 *
 * `*line` is set to NULL when `level` is compiled out
 * (GENESIS_LOG_COMPILE_MASK), filtered by display, or on error. `line` and
 * `level` are evaluated twice: keep them free of side effects.
 *
 * @code{.c}
 * t_genesis_log_live *layer;
 *
 * glive(&layer, GENESIS_LOG_INFO, "%s: waiting", id);
 * for (int pct = 0; pct <= 100; pct += 10)
 *     genesis_log_live_update(layer, "%s: downloading %3d%%", id, pct);
 * genesis_log_live_end(layer, "%s: pull complete", id);
 * @endcode
 */
# define	glive(line, level, ...)	__extension__ ({					\
	int	_glive_status = 0;												\
	if (_GENESIS_LOG_COMPILED(level))									\
		_glive_status = genesis_log_live_begin(line, level,				\
			GENESIS_LOG_HERE, __VA_ARGS__);								\
	else																\
		*(line) = NULL;													\
	_glive_status;														\
})

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/**
 * @brief Begin a live line; prefer the glive() macro.
 *
 * Adds a row at the bottom of the live region of every terminal sink that
 * accepts `level`, and writes the opening text as a regular entry to the
 * other sinks. errno is preserved.
 *
 * @param line		Receives the handle, or NULL when `level` is filtered by
 *					genesis_log_settings.display or on error.
 * @param level		Level of every text of the line.
 * @param location	Call site, see GENESIS_LOG_HERE.
 * @param format	genesis_format() format of the opening text.
 *
 * @return 0 (also when filtered), EINVAL for a NULL `line` or `format` or an
 * invalid level, ENOMEM, or the errno of the first failed write.
 */
int	genesis_log_live_begin(
	t_genesis_log_live		**line,
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	const char				*format,
	...
);

/**
 * @brief Replace the text of a live line and redraw its row.
 *
 * Only terminal sinks are written. Does nothing for a NULL line.
 *
 * @return 0, EINVAL for a NULL format, ENOMEM, or the errno of the first
 * failed write.
 */
int	genesis_log_live_update(
	t_genesis_log_live	*line,
	const char			*format,
	...
);

/**
 * @brief va_list form of genesis_log_live_update().
 */
int	genesis_log_live_vupdate(
	t_genesis_log_live	*line,
	const char			*format,
	va_list				args
);

/**
 * @brief Remove a live line and write its final text as a regular entry.
 *
 * The handle is released, whatever the result. Does nothing for a NULL line.
 *
 * @param line		Handle from genesis_log_live_begin().
 * @param format	Final text; NULL keeps the last text of the line.
 *
 * @return 0, ENOMEM, or the errno of the first failed write.
 */
int	genesis_log_live_end(
	t_genesis_log_live	*line,
	const char			*format,
	...
);

#endif	// GENESIS_INTERFACE_LOG_LIVE_H
