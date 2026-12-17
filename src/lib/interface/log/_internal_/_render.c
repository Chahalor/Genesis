/**
 * @file _render.c
 * @brief Buffers, rendering of compiled layouts and sink output.
 * @details One entry is rendered at most twice (plain and color variant),
 * only for the variants a selected sink needs, then written with one write()
 * per descriptor sink. Terminal sinks holding a live region get the entry
 * between the erase and the redraw of that region, in the same write().
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

	/* Internal */
#include "_log.h"

	/* External */
#include "genesis/interface/format.h"

/* ----| Globals    |----- */

pthread_mutex_t	_log_lock = PTHREAD_MUTEX_INITIALIZER;

/* ----| Internals  |----- */

/**
 * Tree pieces like tree(1): [ascii, utf8][pipe, item, last, text].
 * UTF-8 as bytes, whatever the compiler's execution character set:
 * "│   ", "├── ", "└── ", "│ ".
 */
static const char	*const g_tree[2][4] = {
	{"|   ", "|-- ", "`-- ", "| "},
	{"\xe2\x94\x82   ", "\xe2\x94\x9c\xe2\x94\x80\xe2\x94\x80 ",
		"\xe2\x94\x94\xe2\x94\x80\xe2\x94\x80 ", "\xe2\x94\x82 "},
};

enum e_log_tree { TREE_PIPE, TREE_ITEM, TREE_LAST, TREE_TEXT };

/** @brief Scope depth of the calling thread. */
static _Thread_local unsigned	g_depth;

/** @brief Set by genesis_log_scope_end() for the closing line. */
static _Thread_local bool		g_last;

/** @brief Set while a callback sink runs: its own logs are dropped. */
static _Thread_local bool		g_in_sink;

/** @brief Last strftime() result of the calling thread. */
static _Thread_local struct s_log_time_cache
{
	time_t		second;
	const char	*format;
	unsigned	generation;
	bool		valid;
	size_t		length;
	char		text[128];
}	g_time;

/** @brief Make room for `extra` more bytes. */
static bool	_buf_reserve(
	t_log_buf	*buf,
	size_t		extra
)
{
	size_t	capacity;
	char	*data;

	if (buf->error)
		return (false);
	if (extra <= buf->capacity - buf->length)
		return (true);
	if (extra > SIZE_MAX / 2 - buf->length)
		return (buf->error = EOVERFLOW, false);
	capacity = buf->capacity ? buf->capacity : 64;
	while (capacity - buf->length < extra)
		capacity *= 2;
	data = buf->heap ? realloc(buf->data, capacity) : malloc(capacity);
	if (!data)
		return (buf->error = ENOMEM, false);
	if (!buf->heap && buf->length)
		memcpy(data, buf->data, buf->length);
	buf->data = data;
	buf->capacity = capacity;
	buf->heap = true;
	return (true);
}

/** @brief Append a decimal number. */
static void	_put_long(
	t_log_buf	*buf,
	long		value
)
{
	char			digits[24];
	size_t			at = sizeof(digits);
	unsigned long	u = value < 0 ? 0UL - (unsigned long)value : (unsigned long)value;

	do
	{
		digits[--at] = (char)('0' + u % 10);
		u /= 10;
	}	while (u);
	if (value < 0)
		digits[--at] = '-';
	_log_buf_append(buf, digits + at, sizeof(digits) - at);
}

/** @brief Append a C string, nothing for NULL. */
static void	_put_str(
	t_log_buf	*buf,
	const char	*text
)
{
	if (text)
		_log_buf_append(buf, text, strlen(text));
}

/** @brief Append `second`, formatted once per second and thread. */
static void	_put_time(
	t_log_buf	*buf,
	const char	*format,
	time_t		second
)
{
	struct tm	tm;

	if (!g_time.valid || g_time.second != second || g_time.format != format
		|| g_time.generation != _log_state.generation)
	{
		if (!localtime_r(&second, &tm))
			return ;
		g_time.length = strftime(g_time.text, sizeof(g_time.text), format, &tm);
		g_time.second = second;
		g_time.format = format;
		g_time.generation = _log_state.generation;
		g_time.valid = true;
	}
	_log_buf_append(buf, g_time.text, g_time.length);
}

/** @brief Append the strerror() text of `error`. */
static void	_put_strerror(
	t_log_buf	*buf,
	int			error
)
{
	char	text[256];

	if (strerror_r(error, text, sizeof(text)))
		_put_long(buf, error);
	else
		_put_str(buf, text);
}

/**
 * @brief Append a tree prefix of `depth` columns ending with `end`.
 *
 * Streaming cannot know which child is the last one, so every entry uses
 * TREE_ITEM; only a scope's closing line uses TREE_LAST.
 */
static void	_put_tree(
	t_log_buf		*out,
	unsigned		depth,
	bool			fancy,
	enum e_log_tree	end
)
{
	for (unsigned i = 1; i < depth; i++)
		_put_str(out, g_tree[fancy][TREE_PIPE]);
	_put_str(out, g_tree[fancy][end]);
}

/** @brief Render one entry: the layout line, then continuation lines. */
void	_log_render(
	t_log_buf			*out,
	const t_log_layout	*layout,
	const t_log_record	*r,
	bool				fancy
)
{
	const char	*end = r->msg + r->msg_length;
	const char	*cut = memchr(r->msg, '\n', r->msg_length);
	const char	*line;
	const char	*name;

	// the tree prefix opens the line, before the whole layout
	if (r->depth)
		_put_tree(out, r->depth, fancy, r->last ? TREE_LAST : TREE_ITEM);
	for (size_t i = 0; i < layout->count; i++)
	{
		const t_log_seg	*seg = &layout->segs[i];

		switch (seg->kind)
		{
			case LOG_SEG_LIT:
				_log_buf_append(out, layout->text + seg->offset, seg->length);
				break ;
			case LOG_SEG_TIME:
				_put_time(out, layout->text + seg->offset, r->time.tv_sec);
				break ;
			case LOG_SEG_FUNC:
				_put_str(out, r->location.func);
				break ;
			case LOG_SEG_FILE:
				_put_str(out, r->location.file);
				break ;
			case LOG_SEG_LINE:
				_put_long(out, r->location.line);
				break ;
			case LOG_SEG_CODE:
				_put_long(out, r->code);
				break ;
			case LOG_SEG_ERRNO_INT:
				_put_long(out, r->error);
				break ;
			case LOG_SEG_ERRNO_STR:
				name = _log_errno_name(r->error);
				if (name)
					_put_str(out, name);
				else
					_put_long(out, r->error);
				break ;
			case LOG_SEG_ERRNO_MSG:
				_put_strerror(out, r->error);
				break ;
			case LOG_SEG_THREAD:
				_put_long(out, r->thread ? r->thread : _log_thread_id());
				break ;
			case LOG_SEG_PID:
				_put_long(out, r->pid ? r->pid : (long)getpid());
				break ;
			case LOG_SEG_TREE:
				break ;
			case LOG_SEG_MSG:
				_log_buf_append(out, r->msg, (size_t)((cut ? cut : end) - r->msg));
				break ;
		}
	}
	_log_buf_append(out, "\n", 1);
	while (layout->has_msg && cut && cut + 1 < end)
	{
		line = cut + 1;
		cut = memchr(line, '\n', (size_t)(end - line));
		_put_tree(out, r->depth + 1, fancy, TREE_TEXT);
		_log_buf_append(out, line, (size_t)((cut ? cut : end) - line));
		_log_buf_append(out, "\n", 1);
	}
	_log_buf_append(out, "", 1);
	if (!out->error)
		out->length--;
}

/** @brief write() every byte, retrying on EINTR. */
static int	_write_all(
	int			fd,
	const char	*data,
	size_t		length
)
{
	ssize_t	written;

	while (length)
	{
		written = write(fd, data, length);
		if (written < 0)
		{
			if (errno == EINTR)
				continue ;
			return (errno);
		}
		data += written;
		length -= (size_t)written;
	}
	return (0);
}

/* ----| Public     |----- */

void	_log_buf_append(
	t_log_buf	*buf,
	const char	*bytes,
	size_t		length
)
{
	if (!length || !_buf_reserve(buf, length))
		return ;
	memcpy(buf->data + buf->length, bytes, length);
	buf->length += length;
}

void	_log_buf_vformat(
	t_log_buf	*buf,
	const char	*format,
	va_list		args
)
{
	size_t	room;
	size_t	needed;

	if (buf->error)
		return ;
	room = buf->capacity - buf->length;
	needed = genesis_vsformat(room ? buf->data + buf->length : NULL, room,
		format, args);
	if (needed == SIZE_MAX)
	{
		buf->error = errno ? errno : EINVAL;
		return ;
	}
	if (needed >= room)
	{
		// second pass: the message did not fit, custom tags run again
		if (!_buf_reserve(buf, needed + 1))
			return ;
		if (genesis_vsformat(buf->data + buf->length, needed + 1, format, args)
			== SIZE_MAX)
		{
			buf->error = errno ? errno : EINVAL;
			return ;
		}
	}
	buf->length += needed;
}

void	_log_buf_free(
	t_log_buf	*buf
)
{
	if (buf->heap)
		free(buf->data);
	*buf = (t_log_buf){0};
}

unsigned	*_log_depth(void)
{
	return (&g_depth);
}

bool	*_log_last(void)
{
	return (&g_last);
}

bool	*_log_in_sink(void)
{
	return (&g_in_sink);
}

bool	_log_shown(
	t_genesis_log_level	level
)
{
	unsigned	mask;

	if (g_in_sink || (unsigned)level >= GENESIS_LOG_MAX_LEVEL)
		return (false);
	mask = GENESIS_LOG_MASK(level);
	return ((_log_state.display & mask)
		&& (!_log_state.sink_count || (_log_state.sink_levels & mask)));
}

bool	_log_kept(
	t_genesis_log_level	level
)
{
	return (!g_in_sink && (unsigned)level < GENESIS_LOG_MAX_LEVEL
		&& _log_state.history_capacity
		&& (_log_state.history_levels & GENESIS_LOG_MASK(level)));
}

bool	_log_wanted(
	t_genesis_log_level	level
)
{
	return (_log_shown(level) || _log_kept(level));
}

void	_log_record_init(
	t_log_record			*record,
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	int						error,
	const char				*msg,
	size_t					msg_length
)
{
	*record = (t_log_record){level, location, code, error, g_depth, g_last,
		{0, 0}, 0, 0, msg, msg_length};
	clock_gettime(CLOCK_REALTIME, &record->time);
}

int	_log_write(
	const t_log_record	*r,
	unsigned			flags
)
{
	char		plain[GENESIS_LOG_STACK_BUFFER * 2];
	char		color[GENESIS_LOG_STACK_BUFFER * 2];
	t_log_buf	out[2] = {
		{plain, 0, sizeof(plain), false, 0},
		{color, 0, sizeof(color), false, 0},
	};
	bool		rendered[2] = {false, false};
	t_log_sinkd	*sinks = _log_state.sink_count ? _log_state.sinks : &_log_state.fallback;
	size_t		count = _log_state.sink_count ? _log_state.sink_count : 1;
	int			status = 0;
	int			result;

	for (size_t i = 0; i < count; i++)
	{
		t_log_sinkd			*s = &sinks[i];
		const bool			tty = !s->callback && s->tty;
		const bool			region = tty && (_log_state.live_count || s->live_rows);
		const t_log_record	*entry = r;

		if (!(flags & (tty ? LOG_TO_TTY : LOG_TO_OTHER)))
			continue ;
		if (entry && !(flags & LOG_ALL_LEVELS)
			&& !(s->levels & GENESIS_LOG_MASK(entry->level)))
			entry = NULL;
		if (!entry && !region)
			continue ;
		if (entry && !rendered[tty])
		{
			_log_render(&out[tty], &_log_state.layouts[entry->level][tty], entry,
				tty && _log_state.utf8);
			rendered[tty] = true;
		}
		result = entry ? out[tty].error : 0;
		if (!result && s->callback)
		{
			g_in_sink = true;
			s->callback(s->context, entry->level, out[0].data, out[0].length);
			g_in_sink = false;
		}
		else if (!result && !region)
			result = _write_all(s->fd, out[tty].data, out[tty].length);
		else if (!result)
		{
			char		stack[GENESIS_LOG_STACK_BUFFER * 2];
			t_log_buf	frame = {stack, 0, sizeof(stack), false, 0};

			_log_live_erase(&frame, s);
			if (entry)
				_log_buf_append(&frame, out[1].data, out[1].length);
			_log_live_draw(&frame, s);
			result = frame.error ? frame.error
				: _write_all(s->fd, frame.data, frame.length);
			_log_buf_free(&frame);
		}
		if (!status)
			status = result;
	}
	_log_buf_free(&out[0]);
	_log_buf_free(&out[1]);
	return (status);
}

int	_log_emit_record(
	const t_log_record	*r
)
{
	int	status = 0;

	pthread_mutex_lock(&_log_lock);
	if (_log_kept(r->level))
		_log_history_push(r);
	if (_log_shown(r->level))
		status = _log_write(r, LOG_TO_TTY | LOG_TO_OTHER);
	pthread_mutex_unlock(&_log_lock);
	return (status);
}

int	_log_emit(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	int						error,
	const char				*suffix,
	const char				*format,
	va_list					args
)
{
	char			stack[GENESIS_LOG_STACK_BUFFER];
	t_log_buf		msg = {stack, 0, sizeof(stack), false, 0};
	t_log_record	record;
	int				status;

	_log_buf_vformat(&msg, format, args);
	_put_str(&msg, suffix);
	status = msg.error;
	if (!status)
	{
		_log_record_init(&record, level, location, code, error, msg.data,
			msg.length);
		status = _log_emit_record(&record);
	}
	_log_buf_free(&msg);
	return (status);
}
