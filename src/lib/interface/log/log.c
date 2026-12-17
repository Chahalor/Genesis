/**
 * @file log.c
 * @brief Public entry points for the `interface/log` module: messages,
 * scopes and dumps.
 * @details Every entry point saves errno on entry and restores it on return.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>

	/* Internal */
#include "_internal_/_log.h"

	/* External */
		//...

/* ----| Internals  |----- */

/** @brief Validate the common arguments and make sure settings are applied. */
static int	_check(
	t_genesis_log_level	level,
	const char			*format
)
{
	if ((unsigned)level >= GENESIS_LOG_MAX_LEVEL || !format)
		return (EINVAL);
	return (_log_ready());
}

/* ----| Public     |----- */

int	genesis_vlog(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	const char				*format,
	va_list					args
)
{
	const int	saved = errno;
	int			status;

	status = _check(level, format);
	if (!status && _log_wanted(level))
		status = _log_emit(level, location, code, saved, NULL, format, args);
	errno = saved;
	return (status);
}

int	genesis_log(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	int						code,
	const char				*format,
	...
)
{
	va_list	args;
	int		status;

	va_start(args, format);
	status = genesis_vlog(level, location, code, format, args);
	va_end(args);
	return (status);
}

int	genesis_log_errno(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	const char				*format,
	...
)
{
	const int	saved = errno;
	char		suffix[256] = ": ";
	va_list		args;
	int			status;

	status = _check(level, format);
	if (!status && _log_wanted(level))
	{
		if (strerror_r(saved, suffix + 2, sizeof(suffix) - 2))
			suffix[1] = '\0';
		va_start(args, format);
		status = _log_emit(level, location, saved, saved, suffix, format, args);
		va_end(args);
	}
	errno = saved;
	return (status);
}

t_genesis_log_scope	genesis_log_scope_begin(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	bool					timed,
	const char				*format,
	...
)
{
	const int			saved = errno;
	t_genesis_log_scope	scope = {GENESIS_LOG_SCOPE_NONE, timed, level, location,
		{0, 0}};
	va_list				args;

	if (!_check(level, format)
		&& (_log_state.display & GENESIS_LOG_MASK(level)))
	{
		if (_log_wanted(level))
		{
			va_start(args, format);
			_log_emit(level, location, 0, saved, NULL, format, args);
			va_end(args);
		}
		scope.depth = (*_log_depth())++;
		if (timed && clock_gettime(CLOCK_MONOTONIC, &scope.start))
			scope.timed = false;
	}
	errno = saved;
	return (scope);
}

void	genesis_log_scope_end(
	t_genesis_log_scope	*scope
)
{
	const int		saved = errno;
	struct timespec	now;
	double			ms;

	if (!scope || scope->depth == GENESIS_LOG_SCOPE_NONE)
		return ;
	if (scope->timed && !clock_gettime(CLOCK_MONOTONIC, &now))
	{
		ms = (double)(now.tv_sec - scope->start.tv_sec) * 1e3
			+ (double)(now.tv_nsec - scope->start.tv_nsec) / 1e6;
		// the closing line ends the scope's branch, one level below its header
		*_log_depth() = scope->depth + 1;
		*_log_last() = true;
		genesis_log(scope->level, scope->location, 0, "done in %.3f ms", ms);
		*_log_last() = false;
	}
	*_log_depth() = scope->depth;
	scope->depth = GENESIS_LOG_SCOPE_NONE;
	errno = saved;
}

int	genesis_log_dump(
	t_genesis_log_level		level,
	t_genesis_log_location	location,
	t_genesis_log_dump		dump,
	const void				*data,
	const char				*format,
	...
)
{
	const int				saved = errno;
	char					stack[GENESIS_LOG_STACK_BUFFER];
	t_log_buf				msg = {stack, 0, sizeof(stack), false, 0};
	t_genesis_log_writer	writer = {{0}, 0};
	t_log_record			record;
	va_list					args;
	int						status;

	status = dump ? _check(level, format) : EINVAL;
	if (!status && _log_wanted(level))
	{
		va_start(args, format);
		_log_buf_vformat(&msg, format, args);
		va_end(args);
		if (!msg.error)
			dump(&writer, data);
		if (!msg.error && !writer.text.error && writer.text.length)
		{
			_log_buf_append(&msg, "\n", 1);
			_log_buf_append(&msg, writer.text.data, writer.text.length);
		}
		status = msg.error ? msg.error : writer.text.error;
		if (!status)
		{
			record = (t_log_record){level, location, 0, saved, *_log_depth(),
				false, msg.data, msg.length};
			status = _log_emit_record(&record);
		}
		_log_buf_free(&writer.text);
		_log_buf_free(&msg);
	}
	errno = saved;
	return (status);
}

int	genesis_log_wprint(
	t_genesis_log_writer	*writer,
	const char				*format,
	...
)
{
	char		stack[GENESIS_LOG_STACK_BUFFER];
	t_log_buf	line = {stack, 0, sizeof(stack), false, 0};
	const char	*at;
	const char	*cut;
	va_list		args;

	if (!writer)
		return (EINVAL);
	if (!format && !writer->text.error)
		writer->text.error = EINVAL;
	if (writer->text.error)
		return (writer->text.error);
	va_start(args, format);
	_log_buf_vformat(&line, format, args);
	va_end(args);
	if (line.error)
		writer->text.error = line.error;
	at = line.data;
	while (!line.error && !writer->text.error)
	{
		cut = memchr(at, '\n', (size_t)(line.data + line.length - at));
		for (unsigned i = 0; i < writer->nest; i++)
			_log_buf_append(&writer->text, "  ", 2);
		_log_buf_append(&writer->text, at,
			(size_t)((cut ? cut : line.data + line.length) - at));
		_log_buf_append(&writer->text, "\n", 1);
		if (!cut)
			break ;
		at = cut + 1;
	}
	_log_buf_free(&line);
	return (writer->text.error);
}

void	genesis_log_wpush(
	t_genesis_log_writer	*writer
)
{
	if (writer)
		writer->nest++;
}

void	genesis_log_wpop(
	t_genesis_log_writer	*writer
)
{
	if (writer && writer->nest)
		writer->nest--;
}
