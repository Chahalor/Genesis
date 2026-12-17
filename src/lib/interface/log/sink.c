/**
 * @file sink.c
 * @brief Sink registration for `interface/log`.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

	/* Internal */
#include "_internal_/_log.h"

/* ----| Internals  |----- */

/** @brief isatty() without the ENOTTY it leaves in errno for files. */
static bool	_is_tty(
	int	fd
)
{
	const int	saved = errno;
	const bool	tty = isatty(fd);

	errno = saved;
	return (tty);
}

/** @brief Append one sink to the state. */
static int	_sink_add(
	t_log_sinkd	sink
)
{
	t_log_sinkd	*grown;

	grown = realloc(_log_state.sinks,
		(_log_state.sink_count + 1) * sizeof(*grown));
	if (!grown)
		return (ENOMEM);
	grown[_log_state.sink_count++] = sink;
	_log_state.sinks = grown;
	_log_state.sink_levels |= sink.levels;
	return (0);
}

/* ----| Public     |----- */

int	genesis_log_sink_path(
	const char	*path,
	unsigned	levels
)
{
	int	fd;
	int	status;

	if (!path || !levels)
		return (EINVAL);
	fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
	if (fd < 0)
		return (errno);
	status = _sink_add((t_log_sinkd){levels, fd, true, _is_tty(fd), NULL, NULL, 0});
	if (status)
		close(fd);
	return (status);
}

int	genesis_log_sink_fd(
	int			fd,
	unsigned	levels
)
{
	if (fd < 0 || !levels)
		return (EINVAL);
	return (_sink_add((t_log_sinkd){levels, fd, false, _is_tty(fd), NULL, NULL, 0}));
}

int	genesis_log_sink_callback(
	t_genesis_log_sink	callback,
	void				*context,
	unsigned			levels
)
{
	if (!callback || !levels)
		return (EINVAL);
	return (_sink_add((t_log_sinkd){levels, -1, false, false, callback, context, 0}));
}

void	genesis_log_close(void)
{
	pthread_mutex_lock(&_log_lock);
	// erase the live regions: their lines are released below
	_log_live_release();
	_log_write(NULL, LOG_TO_TTY);
	for (size_t i = 0; i < _log_state.sink_count; i++)
		if (_log_state.sinks[i].owned)
			close(_log_state.sinks[i].fd);
	free(_log_state.sinks);
	_log_state.sinks = NULL;
	_log_state.sink_count = 0;
	_log_state.sink_levels = 0;
	_log_settings_release();
	pthread_mutex_unlock(&_log_lock);
}
