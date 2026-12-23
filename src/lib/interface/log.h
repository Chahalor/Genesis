/**
 * @file log.h
 * @brief Public API for the `interface/log` module.
 *
 * Levels outside GENESIS_LOG_COMPILE_MASK are compiled out of the macros.
 * The macros take the format inside `...` (plain C99 variadics), so they
 * build under -std=c11 -pedantic.
 *
 * Three levels of use:
 * - plain lines: glog(), glog_code(), glog_errno();
 * - automatic nesting: glog_scope() indents every log of the calling thread,
 *   callees included, until the enclosing block ends;
 * - structured dumps: glog_dump() renders data through a callback into one
 *   buffered entry, written with a single write().
 *
 * Every `format` parameter goes through genesis_vsformat(), so custom tags
 * (`%{JSON}`, `%{UUID}`, ...) work in messages. The line layout itself is set
 * in genesis_log_settings (see log/settings.h).
 *
 * Logging functions preserve errno. Writes to one sink are serialized per
 * entry; settings and sink changes require external synchronization. Live
 * lines (log/live.h) and the history are thread-safe.
 *
 * @author	@Chahalor
 * @date	30/03/2026
 */

#ifndef GENESIS_INTERFACE_LOG_H
# define GENESIS_INTERFACE_LOG_H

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
# include "log/types.h"
# include "log/settings.h"

/* -----| Modules   |----- */
	//...

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

/**
 * @brief Levels compiled into this translation unit.
 *
 * Define it before including log.h (or with -D). A macro call whose level is
 * outside the mask evaluates none of its arguments and yields 0; with
 * optimization it leaves no code. The `level` argument of the macros is
 * evaluated twice: keep it free of side effects.
 *
 * @code{.c}
 * // cc -DGENESIS_LOG_COMPILE_MASK='(GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG))'
 * @endcode
 */
# ifndef GENESIS_LOG_COMPILE_MASK
#  define	GENESIS_LOG_COMPILE_MASK	GENESIS_LOG_MASK_ALL
# endif

/**
 * @brief Location of the current call site.
 */
# define	GENESIS_LOG_HERE	((t_genesis_log_location){__func__, __FILE__, __LINE__})

/**
 * @brief Log one message at the call site, code 0.
 *
 * @code{.c}
 * glog(GENESIS_LOG_INFO, "listening on %d", port);
 * glog(GENESIS_LOG_DEBUG, "config: %{JSON}", config);
 * @endcode
 */
# define	glog(level, ...)	\
	_GENESIS_LOG_IF(level, genesis_log(level, GENESIS_LOG_HERE, 0, __VA_ARGS__))

/**
 * @brief Log one message at the call site with an explicit code.
 *
 * @code{.c}
 * glog_code(GENESIS_LOG_WARN, status, "retrying %s", host);
 * @endcode
 */
# define	glog_code(level, code, ...)	\
	_GENESIS_LOG_IF(level, genesis_log(level, GENESIS_LOG_HERE, code, __VA_ARGS__))

/**
 * @brief Log one message followed by `: strerror(errno)`, code errno.
 *
 * @code{.c}
 * if (fd < 0)
 *     glog_errno(GENESIS_LOG_ERROR, "open %s", path);
 * @endcode
 */
# define	glog_errno(level, ...)	\
	_GENESIS_LOG_IF(level, genesis_log_errno(level, GENESIS_LOG_HERE, __VA_ARGS__))

/**
 * @brief Log a scope header and nest the thread's logs until the block ends.
 *
 * Declares a hidden variable whose cleanup closes the scope, also on
 * `return`, `break` or `goto` out of the block. Being a declaration, it must
 * appear inside a braced block. Use genesis_log_scope_begin() / _end() for a
 * scope that does not follow a block.
 *
 * @code{.c}
 * void load_config(const char *path) {
 *     glog_scope(GENESIS_LOG_INFO, "load config %s", path);
 *     glog(GENESIS_LOG_DEBUG, "parsing");  // depth 1
 *     parse(path);                         // its logs: depth 2
 * }                                        // depth restored
 * @endcode
 */
# define	glog_scope(level, ...)	\
	_GENESIS_LOG_SCOPE(level, false, __VA_ARGS__)

/**
 * @brief glog_scope() that also logs `done in <ms> ms` when it closes.
 *
 * The closing line has the scope's level and location, at the header's depth.
 *
 * @code{.c}
 * {
 *     glog_scope_timed(GENESIS_LOG_INFO, "rebuild index");
 *     rebuild();
 * }   // "rebuild index" ... then "done in 12.408 ms"
 * @endcode
 */
# define	glog_scope_timed(level, ...)	\
	_GENESIS_LOG_SCOPE(level, true, __VA_ARGS__)

/**
 * @brief Render `data` through `dump` as one entry titled by `format`.
 *
 * @code{.c}
 * glog_dump(GENESIS_LOG_DEBUG, dump_request, &request, "request #%d", id);
 * @endcode
 */
# define	glog_dump(level, dump, data, ...)	\
	_GENESIS_LOG_IF(level, genesis_log_dump(level, GENESIS_LOG_HERE, dump, data, __VA_ARGS__))

/* -----| Internals |----- */

# define	_GENESIS_LOG_CAT(a, b)	_GENESIS_LOG_CAT_(a, b)
# define	_GENESIS_LOG_CAT_(a, b)	a ## b

# define	_GENESIS_LOG_COMPILED(level)	\
	((GENESIS_LOG_COMPILE_MASK) & GENESIS_LOG_MASK(level))

/* Statement expression: a filtered call used as a statement must not trip
 * -Wunused-value, which `cond ? call : 0` does under gcc. */
# define	_GENESIS_LOG_IF(level, call)	\
	__extension__ ({ int _glog_status = 0; if (_GENESIS_LOG_COMPILED(level)) _glog_status = (call); _glog_status; })

# define	_GENESIS_LOG_SCOPE(level, timed, ...)					\
	t_genesis_log_scope _GENESIS_LOG_CAT(_glog_scope_, __COUNTER__)		\
	__attribute__((cleanup(genesis_log_scope_end))) =					\
	_GENESIS_LOG_COMPILED(level)										\
	? genesis_log_scope_begin(level, GENESIS_LOG_HERE, timed, __VA_ARGS__)	\
	: (t_genesis_log_scope){.depth = GENESIS_LOG_SCOPE_NONE}

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/*
 * No __attribute__((format(printf))): `%{TAG}` conversions would fail
 * -Wformat under -Werror.
 */

/* -----| Sinks     |----- */

/**
 * @brief Open `path` in append mode and send the `levels` mask to it.
 *
 * Without any sink, every level goes to stderr. Once a sink exists, levels
 * no sink selects are dropped. A level may reach several sinks.
 *
 * @param path		File created with mode 0644 if absent.
 * @param levels	Mask built with GENESIS_LOG_MASK().
 *
 * @return 0, EINVAL for a NULL path or empty mask, ENOMEM, or the errno of
 * the failed open().
 *
 * @code{.c}
 * genesis_log_sink_path("app.log", GENESIS_LOG_MASK_ALL);
 * genesis_log_sink_fd(STDERR_FILENO, GENESIS_LOG_MASK(GENESIS_LOG_ERROR));
 * @endcode
 */
int	genesis_log_sink_path(
	const char	*path,
	unsigned	levels
);

/**
 * @brief Send the `levels` mask to a caller-owned descriptor.
 *
 * @param fd		Borrowed descriptor, never closed by the module.
 * @param levels	Mask built with GENESIS_LOG_MASK().
 *
 * @return 0, EINVAL for a negative fd or empty mask, or ENOMEM.
 */
int	genesis_log_sink_fd(
	int			fd,
	unsigned	levels
);

/**
 * @brief Send the `levels` mask to a user callback.
 *
 * The callback runs on the logging thread, once per entry, with colors
 * stripped. Use it for syslog, network forwarding, in-memory capture or
 * tests.
 *
 * @param callback	Non-NULL sink callback.
 * @param context	Borrowed pointer forwarded to every call.
 * @param levels	Mask built with GENESIS_LOG_MASK().
 *
 * @return 0, EINVAL for a NULL callback or empty mask, or ENOMEM.
 *
 * @code{.c}
 * static void capture(void *ctx, t_genesis_log_level level, const char *entry, size_t len) {
 *     (void)level;
 *     buffer_append(ctx, entry, len);
 * }
 * genesis_log_sink_callback(capture, &buffer, GENESIS_LOG_MASK_ALL);
 * @endcode
 */
int	genesis_log_sink_callback(
	t_genesis_log_sink	callback,
	void				*context,
	unsigned			levels
);

/**
 * @brief Remove every sink, closing the files opened by the module, and
 * release the compiled settings.
 *
 * Logging falls back to stderr afterwards and applies genesis_log_settings
 * again on its next call. The history is dropped, and live lines still open
 * are erased from the terminals and released: their handles become invalid.
 * Call it at exit to leave nothing allocated.
 */
void	genesis_log_close(void);

/* -----| Messages  |----- */

/**
 * @brief Log one message; prefer the glog() / glog_code() macros.
 *
 * Nothing is written, and 0 returned, when `level` is outside
 * genesis_log_settings.display.
 *
 * @param level		Level index below GENESIS_LOG_MAX_LEVEL.
 * @param location	Call site, see GENESIS_LOG_HERE.
 * @param code		Value printed by `%{CODE}`.
 * @param format	genesis_format() format of the message.
 *
 * @return 0, EINVAL for an invalid level or NULL format, ENOMEM, or the
 * errno of the first failed write.
 */
int	genesis_log(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	const char				*format,
	...
);

/**
 * @brief va_list form of genesis_log().
 */
int	genesis_vlog(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	const char				*format,
	va_list					args
);

/**
 * @brief genesis_log() with code errno and `: strerror(errno)` appended.
 *
 * errno is read on entry, before any work of the module.
 */
int	genesis_log_errno(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	const char				*format,
	...
);

/* -----| Scopes    |----- */

/**
 * @brief Log the scope header, then nest the thread's logs one level deeper.
 *
 * The depth grows only when `level` is in genesis_log_settings.display, so
 * hidden scopes do not indent their children; such a scope returns depth
 * GENESIS_LOG_SCOPE_NONE and closes silently.
 *
 * @param timed	Log `done in <ms> ms` when the scope closes.
 *
 * @return The handle to pass to genesis_log_scope_end().
 *
 * @code{.c}
 * t_genesis_log_scope scope = genesis_log_scope_begin(GENESIS_LOG_INFO,
 *     GENESIS_LOG_HERE, false, "batch %d", n);
 * ...
 * genesis_log_scope_end(&scope);
 * @endcode
 */
t_genesis_log_scope	genesis_log_scope_begin(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	bool					timed,
	const char				*format,
	...
);

/**
 * @brief Restore the thread depth saved in `scope`, then log its duration
 * if it is timed.
 *
 * Closing an outer scope also closes the inner ones left open. No effect for
 * depth GENESIS_LOG_SCOPE_NONE.
 */
void	genesis_log_scope_end(
	t_genesis_log_scope	*scope
);

/* -----| Dumps     |----- */

/**
 * @brief Log `format` as a header line, then the lines written by `dump`.
 *
 * The entry is buffered and written with one write() per sink, so it is never
 * interleaved with other threads.
 *
 * @param dump	Callback receiving the writer and `data`.
 * @param data	Borrowed pointer forwarded to `dump`.
 *
 * @return Same codes as genesis_log().
 *
 * @code{.c}
 * static void dump_request(t_genesis_log_writer *w, const void *data) {
 *     const t_request *r = data;
 *     genesis_log_wprint(w, "method=%s path=%s", r->method, r->path);
 *     genesis_log_wprint(w, "headers:");
 *     genesis_log_wpush(w);
 *     for (size_t i = 0; i < r->n_headers; i++)
 *         genesis_log_wprint(w, "%s: %s", r->headers[i].key, r->headers[i].value);
 *     genesis_log_wpop(w);
 * }
 * @endcode
 */
int	genesis_log_dump(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	t_genesis_log_dump		dump,
	const void				*data,
	const char				*format,
	...
);

/**
 * @brief Append one dump line (`\n` splits it into several).
 *
 * After the first failure the writer ignores further calls and
 * genesis_log_dump() returns that error.
 *
 * @return 0, EINVAL for a NULL format, or ENOMEM.
 */
int	genesis_log_wprint(
	t_genesis_log_writer	*writer,
	const char				*format,
	...
);

/**
 * @brief Indent the following dump lines one level deeper.
 */
void	genesis_log_wpush(
	t_genesis_log_writer	*writer
);

/**
 * @brief Undo one genesis_log_wpush(); no effect at the dump's base level.
 */
void	genesis_log_wpop(
	t_genesis_log_writer	*writer
);

/* -----| History   |----- */

/*
 * The history is a flight recorder: with genesis_log_settings.history = N,
 * the module keeps the last N entries whose level is in
 * genesis_log_settings.history_levels, including the ones display or the
 * sink masks hide, and writes nothing more until a flush. Each entry keeps
 * its original time, location, thread, depth and errno, and is rendered at
 * flush time with the layouts then active. Messages of hidden levels are
 * still formatted when recorded: that is the cost of the history. Levels
 * compiled out (GENESIS_LOG_COMPILE_MASK) never reach it. Live line updates
 * are not recorded; their opening and final texts are. The history
 * functions are thread-safe.
 *
 * @code{.c}
 * genesis_log_settings.history = 256;
 * genesis_log_settings.display = GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
 * genesis_log_settings.apply();
 * ...
 * if (failed)
 *     genesis_log_history_flush();   // the hidden DEBUG context, oldest first
 * @endcode
 */

/**
 * @brief Write every recorded entry, oldest first, to every sink, ignoring
 * display and the sink masks, then clear the history.
 *
 * @return 0, ENOMEM, or the errno of the first failed write. The history is
 * cleared whatever the result.
 */
int	genesis_log_history_flush(void);

/**
 * @brief Pass every recorded entry, oldest first and rendered without
 * colors, to `callback`, then clear the history.
 *
 * Logging from inside the callback is dropped on that thread.
 *
 * @return 0, EINVAL for a NULL callback, or ENOMEM.
 */
int	genesis_log_history_flush_to(
	t_genesis_log_sink	callback,
	void				*context
);

/**
 * @brief Drop every recorded entry without writing it.
 */
void	genesis_log_history_clear(void);

#endif	// GENESIS_INTERFACE_LOG_H
