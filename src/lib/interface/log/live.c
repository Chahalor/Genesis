/**
 * @file live.c
 * @brief Public live lines of `interface/log` (see log/live.h).
 * @details Messages are formatted outside the lock; adding, changing or
 * removing a line and redrawing the regions happen under it.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "_internal_/_log.h"

/* ----| Internals  |----- */

/** @brief Format into a heap buffer that always holds a NUL-terminated text. */
static int	_text(
	t_log_buf	*text,
	const char	*format,
	va_list		args
)
{
	*text = (t_log_buf){0};
	_log_buf_vformat(text, format, args);
	_log_buf_append(text, "", 1);
	if (text->error)
	{
		const int	error = text->error;

		_log_buf_free(text);
		return (error);
	}
	text->length--;
	return (0);
}

/** @brief Record for the regular entry of a line, at its begin depth. */
static void	_record(
	t_log_record				*r,
	const t_genesis_log_live	*line
)
{
	_log_record_init(r, line->level, line->location, 0, errno,
		line->text.data, line->text.length);
	r->depth = line->depth;
	r->last = false;
}

/* ----| Public     |----- */

int	genesis_log_live_begin(
	t_genesis_log_live		**line,
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	const char				*format,
	...
)
{
	const int			saved = errno;
	t_genesis_log_live	*l;
	t_genesis_log_live	**grown;
	t_log_record		r;
	va_list				args;
	int					status;
	int					redraw;

	if (!line)
		return (EINVAL);
	*line = NULL;
	if ((unsigned)level >= GENESIS_LOG_MAX_LEVEL || !format)
		return (EINVAL);
	status = _log_ready();
	if (status || *_log_in_sink()
		|| !(_log_state.display & GENESIS_LOG_MASK(level)))
		return (errno = saved, status);
	if (!(l = calloc(1, sizeof(*l))))
		return (errno = saved, ENOMEM);
	*l = (t_genesis_log_live){level, location, *_log_depth(), {0}};
	va_start(args, format);
	status = _text(&l->text, format, args);
	va_end(args);
	if (status)
		return (free(l), errno = saved, status);
	pthread_mutex_lock(&_log_lock);
	if (_log_state.live_count == _log_state.live_capacity)
	{
		grown = realloc(_log_state.live, (_log_state.live_capacity * 2 + 4)
			* sizeof(*grown));
		if (!grown)
		{
			pthread_mutex_unlock(&_log_lock);
			_log_buf_free(&l->text);
			return (free(l), errno = saved, ENOMEM);
		}
		_log_state.live = grown;
		_log_state.live_capacity = _log_state.live_capacity * 2 + 4;
	}
	_log_state.live[_log_state.live_count++] = l;
	errno = saved;
	_record(&r, l);
	if (_log_kept(level))
		_log_history_push(&r);
	status = _log_write(&r, LOG_TO_OTHER);
	redraw = _log_write(NULL, LOG_TO_TTY);
	pthread_mutex_unlock(&_log_lock);
	*line = l;
	errno = saved;
	return (status ? status : redraw);
}

int	genesis_log_live_vupdate(
	t_genesis_log_live	*line,
	const char			*format,
	va_list				args
)
{
	const int	saved = errno;
	t_log_buf	text;
	int			status;

	if (!line || *_log_in_sink())
		return (0);
	if (!format)
		return (EINVAL);
	status = _text(&text, format, args);
	if (status)
		return (errno = saved, status);
	pthread_mutex_lock(&_log_lock);
	_log_buf_free(&line->text);
	line->text = text;
	status = _log_write(NULL, LOG_TO_TTY);
	pthread_mutex_unlock(&_log_lock);
	errno = saved;
	return (status);
}

int	genesis_log_live_update(
	t_genesis_log_live	*line,
	const char			*format,
	...
)
{
	va_list	args;
	int		status;

	va_start(args, format);
	status = genesis_log_live_vupdate(line, format, args);
	va_end(args);
	return (status);
}

int	genesis_log_live_end(
	t_genesis_log_live	*line,
	const char			*format,
	...
)
{
	const int		saved = errno;
	t_log_buf		text;
	t_log_record	r;
	va_list			args;
	int				status = 0;
	int				result;
	size_t			i = 0;

	if (!line || *_log_in_sink())
		return (0);
	if (format)
	{
		va_start(args, format);
		status = _text(&text, format, args);
		va_end(args);
	}
	pthread_mutex_lock(&_log_lock);
	if (format && !status)
	{
		_log_buf_free(&line->text);
		line->text = text;
	}
	while (i < _log_state.live_count && _log_state.live[i] != line)
		i++;
	if (i < _log_state.live_count)
		memmove(&_log_state.live[i], &_log_state.live[i + 1],
			(--_log_state.live_count - i) * sizeof(*_log_state.live));
	errno = saved;
	_record(&r, line);
	if (_log_kept(line->level))
		_log_history_push(&r);
	// written even when the new text failed: the row must leave the region
	if (_log_shown(line->level))
		result = _log_write(&r, LOG_TO_TTY | LOG_TO_OTHER);
	else
		result = _log_write(NULL, LOG_TO_TTY);
	if (!status)
		status = result;
	pthread_mutex_unlock(&_log_lock);
	_log_buf_free(&line->text);
	free(line);
	errno = saved;
	return (status);
}
