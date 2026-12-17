/**
 * @file _live.c
 * @brief Live region of a terminal sink: erase and draw.
 * @details After a draw the cursor sits at column 0 of the line below the
 * region; erasing moves up the drawn row count and clears to the end of the
 * screen. Rows are cut to the terminal width so none of them wraps.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>

	/* Internal */
#include "_log.h"

	/* External */
#include "genesis/standards/formating.h"

/* ----| Internals  |----- */

/** @brief Terminal size of `fd`, 80x24 when unknown; errno preserved. */
static void	_term_size(
	int			fd,
	unsigned	*cols,
	unsigned	*rows
)
{
	const int		saved = errno;
	struct winsize	size;

	*cols = 80;
	*rows = 24;
	if (!ioctl(fd, TIOCGWINSZ, &size) && size.ws_col && size.ws_row)
	{
		*cols = size.ws_col;
		*rows = size.ws_row;
	}
	errno = saved;
}

/**
 * @brief Append `row` cut to `width` columns, then a reset if it carried
 * escape sequences, then a newline.
 *
 * Escape sequences (`ESC [ ... final`) and UTF-8 continuation bytes take no
 * column; every other byte takes one.
 */
static void	_put_row(
	t_log_buf	*out,
	const char	*row,
	size_t		length,
	unsigned	width
)
{
	unsigned	used = 0;
	bool		escaped = false;
	size_t		i = 0;

	while (i < length)
	{
		if (row[i] == '\033' && i + 1 < length && row[i + 1] == '[')
		{
			escaped = true;
			for (i += 2; i < length && (row[i] < 0x40 || row[i] > 0x7e); i++)
				;
			i++;
			continue ;
		}
		if (((unsigned char)row[i] & 0xc0) != 0x80 && used++ == width)
			break ;
		i++;
	}
	_log_buf_append(out, row, i < length ? i : length);
	if (escaped)
		_log_buf_append(out, GENESIS_RESET, sizeof(GENESIS_RESET) - 1);
	_log_buf_append(out, "\n", 1);
}

/** @brief Append one live line rendered with its level's color layout. */
static void	_put_line(
	t_log_buf					*out,
	const t_genesis_log_live	*line,
	unsigned					width
)
{
	char			stack[GENESIS_LOG_STACK_BUFFER];
	t_log_buf		row = {stack, 0, sizeof(stack), false, 0};
	const char		*cut = memchr(line->text.data, '\n', line->text.length);
	t_log_record	r;

	_log_record_init(&r, line->level, line->location, 0, 0, line->text.data,
		cut ? (size_t)(cut - line->text.data) : line->text.length);
	r.depth = 0;
	r.last = false;
	_log_render(&row, &_log_state.layouts[line->level][1], &r, false);
	if (row.error)
		out->error = out->error ? out->error : row.error;
	else
		_put_row(out, row.data, row.length ? row.length - 1 : 0, width);
	_log_buf_free(&row);
}

/* ----| Internal   |----- */

void	_log_live_erase(
	t_log_buf			*out,
	const t_log_sinkd	*sink
)
{
	char	seq[32];
	int		n;

	if (!sink->live_rows)
		return ;
	n = snprintf(seq, sizeof(seq), "\033[%uA\r\033[J", sink->live_rows);
	_log_buf_append(out, seq, (size_t)n);
}

void	_log_live_draw(
	t_log_buf	*out,
	t_log_sinkd	*sink
)
{
	char		more[64];
	unsigned	cols;
	unsigned	rows;
	size_t		accepted = 0;
	size_t		shown;
	unsigned	drawn = 0;
	int			n;

	_term_size(sink->fd, &cols, &rows);
	rows = rows > 1 ? rows - 1 : 1;
	for (size_t i = 0; i < _log_state.live_count; i++)
		accepted += !!(sink->levels & GENESIS_LOG_MASK(_log_state.live[i]->level));
	shown = accepted <= rows ? accepted : rows - 1;
	for (size_t i = 0; i < _log_state.live_count && drawn < shown; i++)
	{
		if (!(sink->levels & GENESIS_LOG_MASK(_log_state.live[i]->level)))
			continue ;
		_put_line(out, _log_state.live[i], cols - 1);
		drawn++;
	}
	if (accepted > shown)
	{
		n = snprintf(more, sizeof(more), "%s %zu more",
			_log_state.utf8 ? "\xe2\x80\xa6" : "...", accepted - shown);
		_put_row(out, more, (size_t)n, cols - 1);
		drawn++;
	}
	sink->live_rows = drawn;
}

void	_log_live_release(void)
{
	for (size_t i = 0; i < _log_state.live_count; i++)
	{
		_log_buf_free(&_log_state.live[i]->text);
		free(_log_state.live[i]);
	}
	free(_log_state.live);
	_log_state.live = NULL;
	_log_state.live_count = 0;
	_log_state.live_capacity = 0;
}
