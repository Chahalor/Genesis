/**
 * @file settings.h
 * @brief Public workspace for log module settings.
 * @details The application may change genesis_log_settings freely. Runtime
 * code uses only the private configuration published by apply(), which
 * compiles every layout once.
 *
 * Layout elements, placed in any order, omitted ones are not printed:
 * - `%{TIME}` / `%{TIME:<strftime>}`: timestamp, default `%Y-%m-%d %H:%M:%S`.
 * - `%{LEVEL}`: level name, or its index when the name is NULL.
 * - `%{FUNC}`, `%{FILE}`, `%{LINE}`: caller location.
 * - `%{CODE}`: code given to the call (errno for the errno variants).
 * - `%{ERRNO}` / `%{ERRNO:<option>}`: errno read when the log call starts,
 *   for every log call. Options: `int` (default) the number, `str` or
 *   `string` its name (`EINVAL`, the number when the platform has no name),
 *   `msg` its strerror() text.
 * - `%{THREAD}`: kernel thread id (gettid()), `%{PID}`: process id.
 * - `%{TREE}`: accepted for compatibility, prints nothing (see below).
 * - `%{MSG}`: the formatted message.
 * - `%{COLOR}`, `%{RESET}`: level color and reset, empty on non-tty sinks.
 * - `%%`: a literal percent. Any other text is printed as is.
 *
 * Inside scopes, every line starts with a tree(1)-like prefix, before the
 * layout: `│   ` per enclosing scope, then `├── ` (`└── ` for the closing line
 * of a timed scope). Tty sinks under a UTF-8 locale use those characters;
 * other sinks use the ASCII family `|   `, `|-- `, `` `-- ``.
 * Continuation lines (a message containing `\n`, dump lines) print the
 * enclosing pipes, then `│ ` (`| `) and the line.
 */

#ifndef GENESIS_INTERFACE_LOG_SETTINGS_H
# define GENESIS_INTERFACE_LOG_SETTINGS_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Internals |----- */
# include "types.h"

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

typedef struct s_genesis_log_level_settings	t_genesis_log_level_settings;
typedef struct s_genesis_log_settings		t_genesis_log_settings;

/* ************************************************************************** */
/*                                 Structs                                    */
/* ************************************************************************** */

/**
 * @brief Settings of one level slot.
 * @details Strings are borrowed: they must outlive the next successful
 * apply(), which copies what it needs.
 */
struct s_genesis_log_level_settings
{
	const char	*name;		/**< Printed by `%{LEVEL}`; NULL prints the index. */
	const char	*color;		/**< Printed by `%{COLOR}`; NULL prints nothing. */
	const char	*format;	/**< Layout for this level; NULL uses the global one. */
};

/**
 * @brief Mutable public log settings workspace.
 * @details Call apply() after edits to publish a validated snapshot.
 */
struct s_genesis_log_settings
{
	const char						*format;	/**< Global layout, default for every level. */
	t_genesis_log_level_settings	levels[GENESIS_LOG_MAX_LEVEL];
	unsigned						display;	/**< Mask of levels written at all. */
	size_t							history;	/**< Entries kept for genesis_log_history_flush(); 0 disables. */
	unsigned						history_levels;	/**< Levels recorded, shown or not. */
	int								(*apply)(void);
};

/* ************************************************************************** */
/*                                 Globals                                    */
/* ************************************************************************** */

/**
 * @brief Public log settings workspace, initialized to module defaults.
 * @details Defaults: the module default layout, builtin names and colors,
 * no per-level layout, `display = GENESIS_LOG_MASK_ALL`, `history = 0`
 * (disabled), `history_levels = GENESIS_LOG_MASK_ALL`. Direct edits have no
 * runtime effect until apply() succeeds. Synchronize edits and apply calls
 * with other threads using the module.
 * @par Example
 * @code{.c}
 * genesis_log_settings.format =
 *     "%{TIME:%H:%M:%S} %{COLOR}%{LEVEL}%{RESET} %{TREE}%{MSG}";
 * genesis_log_settings.levels[GENESIS_LOG_DEBUG].format =
 *     "%{TIME:%H:%M:%S} %{LEVEL} %{FUNC} (%{FILE}:%{LINE}) %{TREE}%{MSG}";
 * genesis_log_settings.levels[GENESIS_LOG_CUSTOM] =
 *     (t_genesis_log_level_settings){.name = "AUDIT", .color = GENESIS_PURPLE};
 * genesis_log_settings.apply();
 * @endcode
 */
extern t_genesis_log_settings	genesis_log_settings;

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/**
 * @brief Validate, compile and apply the public log settings.
 * @return 0 on success, EINVAL for a NULL global layout or an unknown or
 * malformed layout element, ENOMEM on allocation failure. On failure the
 * active configuration remains unchanged. A new `history` capacity clears
 * the recorded entries.
 * @par Example
 * @code{.c}
 * genesis_log_settings.display = GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
 * int status = genesis_log_settings_apply();
 * @endcode
 */
int	genesis_log_settings_apply(void);

#endif	// GENESIS_INTERFACE_LOG_SETTINGS_H
