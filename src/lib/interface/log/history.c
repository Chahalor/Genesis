/**
 * @file history.c
 * @brief Flight recorder of `interface/log`: the last N entries, shown or
 * not, written only on demand.
 * @details Entries keep a copy of their message and their original record
 * (time, location, thread, depth, errno); they are rendered at flush time.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

	/* Internal */
#include "_internal_/_log.h"

/* ----| Internals  |----- */

/** @brief Entry `i` of the ring, counted from the oldest. */
static t_log_hentry	*_entry(
	size_t	i
)
{
	return (&_log_state.history[(_log_state.history_start + i)
		% _log_state.history_capacity]);
}

/** @brief Forget every entry, keeping their buffers (lock held). */
static void	_drop(void)
{
	_log_state.history_start = 0;
	_log_state.history_count = 0;
}

/* ----| Internal   |----- */

void	_log_history_push(
	const t_log_record	*record
)
{
	const size_t	cap = _log_state.history_capacity;
	const bool		full = _log_state.history_count == cap;
	t_log_hentry	*e;
	char			*text;

	if (!cap)
		return ;
	e = full ? _entry(0) : _entry(_log_state.history_count);
	if (e->capacity < record->msg_length + 1)
	{
		text = realloc(e->text, record->msg_length + 1);
		if (!text)
			return ;	// shortcut: a failed copy drops the entry silently, count drops if it matters
		e->text = text;
		e->capacity = record->msg_length + 1;
	}
	memcpy(e->text, record->msg, record->msg_length);
	e->text[record->msg_length] = '\0';
	e->record = *record;
	e->record.msg = e->text;
	if (!e->record.thread)
		e->record.thread = _log_thread_id();
	if (!e->record.pid)
		e->record.pid = (long)getpid();
	if (full)
		_log_state.history_start = (_log_state.history_start + 1) % cap;
	else
		_log_state.history_count++;
}

int	_log_history_resize(
	size_t	capacity
)
{
	t_log_hentry	*ring = NULL;

	if (capacity && !(ring = calloc(capacity, sizeof(*ring))))
		return (ENOMEM);
	for (size_t i = 0; i < _log_state.history_capacity; i++)
		free(_log_state.history[i].text);
	free(_log_state.history);
	_log_state.history = ring;
	_log_state.history_capacity = capacity;
	_drop();
	return (0);
}

/* ----| Public     |----- */

int	genesis_log_history_flush(void)
{
	const int	saved = errno;
	int			status = 0;
	int			result;

	pthread_mutex_lock(&_log_lock);
	for (size_t i = 0; i < _log_state.history_count; i++)
	{
		result = _log_write(&_entry(i)->record,
			LOG_TO_TTY | LOG_TO_OTHER | LOG_ALL_LEVELS);
		if (!status)
			status = result;
	}
	_drop();
	pthread_mutex_unlock(&_log_lock);
	errno = saved;
	return (status);
}

int	genesis_log_history_flush_to(
	t_genesis_log_sink	callback,
	void				*context
)
{
	const int		saved = errno;
	const t_log_record	*r;
	int					status = 0;

	if (!callback)
		return (EINVAL);
	pthread_mutex_lock(&_log_lock);
	for (size_t i = 0; i < _log_state.history_count; i++)
	{
		char		stack[GENESIS_LOG_STACK_BUFFER * 2];
		t_log_buf	out = {stack, 0, sizeof(stack), false, 0};

		r = &_entry(i)->record;
		_log_render(&out, &_log_state.layouts[r->level][0], r, false);
		if (out.error && !status)
			status = out.error;
		if (!out.error)
		{
			*_log_in_sink() = true;
			callback(context, r->level, out.data, out.length);
			*_log_in_sink() = false;
		}
		_log_buf_free(&out);
	}
	_drop();
	pthread_mutex_unlock(&_log_lock);
	errno = saved;
	return (status);
}

void	genesis_log_history_clear(void)
{
	pthread_mutex_lock(&_log_lock);
	_drop();
	pthread_mutex_unlock(&_log_lock);
}
