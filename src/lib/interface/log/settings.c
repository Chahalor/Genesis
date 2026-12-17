/**
 * @file settings.c
 * @brief Public settings workspace and apply() for `interface/log`.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

	/* Internal */
#include "_internal_/_log.h"

	/* External */
#include "genesis/standards/formating.h"

/* ----| Globals    |----- */

t_log_state	_log_state;

t_genesis_log_settings	genesis_log_settings = {
	.format = GENESIS_INTERFACE_LOG_DEFAULT_FORMAT_,
	.levels = {
		[GENESIS_LOG_ERROR] = {"ERROR", GENESIS_RED, NULL},
		[GENESIS_LOG_WARN] = {"WARN", GENESIS_YELLOW, NULL},
		[GENESIS_LOG_INFO] = {"INFO", GENESIS_BLUE, NULL},
		[GENESIS_LOG_DEBUG] = {"DEBUG", GENESIS_GREEN, NULL},
	},
	.display = GENESIS_LOG_MASK_ALL,
	.history = 0,
	.history_levels = GENESIS_LOG_MASK_ALL,
	.apply = genesis_log_settings_apply,
};

/* ----| Internals  |----- */

/** @brief Whether the locale (LC_ALL, then LC_CTYPE, then LANG) is UTF-8. */
static bool	_locale_utf8(void)
{
	const char	*names[] = {"LC_ALL", "LC_CTYPE", "LANG"};
	const char	*value = NULL;

	for (size_t i = 0; i < 3 && (!value || !*value); i++)
		value = getenv(names[i]);
	for (; value && *value; value++)
		if ((value[0] == 'U' || value[0] == 'u') && (value[1] == 'T' || value[1] == 't')
			&& (value[2] == 'F' || value[2] == 'f')
			&& (value[3] == '8' || (value[3] == '-' && value[4] == '8')))
			return (true);
	return (false);
}

/** @brief Release every layout of a [level][variant] table. */
static void	_layouts_free(
	t_log_layout	layouts[GENESIS_LOG_MAX_LEVEL][2]
)
{
	for (unsigned level = 0; level < GENESIS_LOG_MAX_LEVEL; level++)
	{
		_log_layout_free(&layouts[level][0]);
		_log_layout_free(&layouts[level][1]);
	}
}

/* ----| Public     |----- */

int	genesis_log_settings_apply(void)
{
	const t_genesis_log_settings	*s = &genesis_log_settings;
	t_log_layout					fresh[GENESIS_LOG_MAX_LEVEL][2];
	const char						*format;
	int								status;

	if (!s->format)
		return (EINVAL);
	memset(fresh, 0, sizeof(fresh));
	for (unsigned level = 0; level < GENESIS_LOG_MAX_LEVEL; level++)
	{
		format = s->levels[level].format ? s->levels[level].format : s->format;
		status = _log_layout_compile(&fresh[level][0], format,
			s->levels[level].name, NULL, level);
		if (!status)
			status = _log_layout_compile(&fresh[level][1], format,
				s->levels[level].name, s->levels[level].color, level);
		if (status)
		{
			_layouts_free(fresh);
			return (status);
		}
	}
	pthread_mutex_lock(&_log_lock);
	if (s->history != _log_state.history_capacity
		&& (status = _log_history_resize(s->history)))
	{
		pthread_mutex_unlock(&_log_lock);
		_layouts_free(fresh);
		return (status);
	}
	_layouts_free(_log_state.layouts);
	memcpy(_log_state.layouts, fresh, sizeof(fresh));
	_log_state.display = s->display;
	_log_state.history_levels = s->history_levels;
	_log_state.generation++;
	if (!_log_state.ready)
	{
		status = errno;
		_log_state.fallback = (t_log_sinkd){GENESIS_LOG_MASK_ALL,
			STDERR_FILENO, false, isatty(STDERR_FILENO), NULL, NULL, 0};
		errno = status;		// isatty() sets ENOTTY on files and pipes
		_log_state.utf8 = _locale_utf8();
	}
	_log_state.ready = true;
	pthread_mutex_unlock(&_log_lock);
	return (0);
}

void	_log_settings_release(void)
{
	_layouts_free(_log_state.layouts);
	_log_history_resize(0);
	_log_state.ready = false;
}

int	_log_ready(void)
{
	return (_log_state.ready ? 0 : genesis_log_settings_apply());
}
