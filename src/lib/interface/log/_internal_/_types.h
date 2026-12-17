#ifndef GENESIS_INTERFACE_LOG_INTERNAL_TYPES_H
# define GENESIS_INTERFACE_LOG_INTERNAL_TYPES_H

/**
 * @file _types.h
 * @brief Internal types for `interface/log`.
 *
 * A layout string is compiled by apply() into segments: literal text (level
 * name and colors already folded in) or a dynamic element filled per call.
 */

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stdbool.h>
# include <stddef.h>
# include <time.h>

/* -----| Internals |----- */
# include "genesis/interface/log.h"

/* ************************************************************************** */
/*                                 Macros                                     */
/* ************************************************************************** */

/** @brief Stack bytes of one rendering buffer before it moves to the heap. */
# ifndef GENESIS_LOG_STACK_BUFFER
#  define	GENESIS_LOG_STACK_BUFFER	1024
# endif

/* ************************************************************************** */
/*                                 Enums                                      */
/* ************************************************************************** */

/** @brief Kind of one compiled layout segment. */
enum e_log_seg
{
	LOG_SEG_LIT,		/**< text[offset, length): literal bytes. */
	LOG_SEG_TIME,		/**< text + offset: NUL-terminated strftime format. */
	LOG_SEG_FUNC,
	LOG_SEG_FILE,
	LOG_SEG_LINE,
	LOG_SEG_CODE,
	LOG_SEG_ERRNO_INT,
	LOG_SEG_ERRNO_STR,
	LOG_SEG_ERRNO_MSG,
	LOG_SEG_THREAD,
	LOG_SEG_PID,
	LOG_SEG_TREE,
	LOG_SEG_MSG,
};

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

typedef enum e_log_seg		t_log_seg_kind;
typedef struct s_log_seg	t_log_seg;
typedef struct s_log_layout	t_log_layout;
typedef struct s_log_sinkd	t_log_sinkd;
typedef struct s_log_state	t_log_state;
typedef struct s_log_buf	t_log_buf;
typedef struct s_log_record	t_log_record;

/* ************************************************************************** */
/*                                 Structs                                    */
/* ************************************************************************** */

/** @brief One compiled segment; offsets index the owning layout's text. */
struct s_log_seg
{
	t_log_seg_kind	kind;
	size_t			offset;
	size_t			length;
};

/** @brief Compiled layout of one level and color variant. */
struct s_log_layout
{
	t_log_seg	*segs;
	size_t		count;
	char		*text;		/**< Literal bytes and NUL-terminated options. */
	bool		has_msg;	/**< Continuation lines are printed only then. */
};

/** @brief One registered sink. */
struct s_log_sinkd
{
	unsigned			levels;
	int					fd;			/**< -1 for a callback sink. */
	bool				owned;		/**< fd opened by the module. */
	bool				tty;		/**< Use the color variant. */
	t_genesis_log_sink	callback;
	void				*context;
};

/** @brief Module state published by apply() and the sink functions. */
struct s_log_state
{
	t_log_layout	layouts[GENESIS_LOG_MAX_LEVEL][2];	/**< [level][tty]. */
	unsigned		display;
	unsigned		generation;	/**< Bumped by apply(): invalidates time caches. */
	bool			ready;
	t_log_sinkd		*sinks;
	size_t			sink_count;
	unsigned		sink_levels;	/**< Union of the sink masks. */
	bool			stderr_tty;		/**< Fallback sink when sink_count == 0. */
	bool			utf8;			/**< UTF-8 locale: tty sinks draw │ ├── └── . */
};

/** @brief Growable byte buffer starting on the caller's stack. */
struct s_log_buf
{
	char	*data;
	size_t	length;
	size_t	capacity;
	bool	heap;
	int		error;		/**< First failure; later appends are ignored. */
};

/** @brief Values of one log call, shared by every sink. */
struct s_log_record
{
	t_genesis_log_level		level;
	t_genesis_log_location	location;
	int						code;
	int						error;	/**< errno at entry. */
	unsigned				depth;
	bool					last;	/**< Closing line of a scope: └── . */
	const char				*msg;
	size_t					msg_length;
};

/** @brief Dump writer: lines joined by `\n`, indented by nesting. */
struct s_genesis_log_writer
{
	t_log_buf	text;
	unsigned	nest;
};

#endif	// GENESIS_INTERFACE_LOG_INTERNAL_TYPES_H
