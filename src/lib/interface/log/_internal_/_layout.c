/**
 * @file _layout.c
 * @brief Compile layout strings into segments for `interface/log`.
 * @details Level name, color and reset are constant per level and variant,
 * so they are folded into the surrounding literal text at compile time.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "_log.h"

	/* External */
#include "genesis/standards/formating.h"

/* ----| Internals  |----- */

/** @brief Element names, their segment and whether they take an option. */
static const struct s_log_element
{
	const char		*name;
	t_log_seg_kind	kind;
	bool			option;
}	g_elements[] = {
	{"TIME", LOG_SEG_TIME, true},
	{"FUNC", LOG_SEG_FUNC, false},
	{"FILE", LOG_SEG_FILE, false},
	{"LINE", LOG_SEG_LINE, false},
	{"CODE", LOG_SEG_CODE, false},
	{"ERRNO", LOG_SEG_ERRNO_INT, true},
	{"THREAD", LOG_SEG_THREAD, false},
	{"PID", LOG_SEG_PID, false},
	{"TREE", LOG_SEG_TREE, false},
	{"MSG", LOG_SEG_MSG, false},
};

/** @brief Compilation in progress. */
typedef struct s_log_compile
{
	t_log_buf	text;
	t_log_seg	*segs;
	size_t		count;
	size_t		capacity;
	bool		has_msg;
}	t_log_compile;

/** @brief Append one segment. */
static int	_seg_push(
	t_log_compile	*c,
	t_log_seg_kind	kind,
	size_t			offset,
	size_t			length
)
{
	t_log_seg	*grown;

	if (c->count == c->capacity)
	{
		c->capacity = c->capacity ? c->capacity * 2 : 8;
		grown = realloc(c->segs, c->capacity * sizeof(*grown));
		if (!grown)
			return (ENOMEM);
		c->segs = grown;
	}
	c->segs[c->count++] = (t_log_seg){kind, offset, length};
	return (0);
}

/** @brief Append literal bytes, merged with a literal segment just before. */
static int	_lit_push(
	t_log_compile	*c,
	const char		*bytes,
	size_t			length
)
{
	t_log_seg	*last = c->count ? &c->segs[c->count - 1] : NULL;

	if (!length)
		return (0);
	if (last && last->kind == LOG_SEG_LIT
		&& last->offset + last->length == c->text.length)
		last->length += length;
	else if (_seg_push(c, LOG_SEG_LIT, c->text.length, length))
		return (ENOMEM);
	_log_buf_append(&c->text, bytes, length);
	return (c->text.error);
}

/** @brief Map an ERRNO option to its segment kind. */
static int	_errno_kind(
	const char		*option,
	size_t			length,
	t_log_seg_kind	*kind
)
{
	if (!option || (length == 3 && !memcmp(option, "int", 3)))
		*kind = LOG_SEG_ERRNO_INT;
	else if ((length == 3 && !memcmp(option, "str", 3))
		|| (length == 6 && !memcmp(option, "string", 6)))
		*kind = LOG_SEG_ERRNO_STR;
	else if (length == 3 && !memcmp(option, "msg", 3))
		*kind = LOG_SEG_ERRNO_MSG;
	else
		return (EINVAL);
	return (0);
}

/** @brief Compile one `%{NAME[:option]}` element. */
static int	_element_push(
	t_log_compile	*c,
	const char		*name,
	size_t			name_length,
	const char		*option,
	size_t			option_length,
	const char		*level_name,
	const char		*color,
	unsigned		level
)
{
	char			index[16];
	size_t			offset;
	t_log_seg_kind	kind;

	if (option && !option_length)
		option = NULL;
	if (name_length == 5 && !memcmp(name, "LEVEL", 5) && !option)
	{
		if (level_name)
			return (_lit_push(c, level_name, strlen(level_name)));
		index[0] = (char)('0' + level / 10);
		index[1] = (char)('0' + level % 10);
		return (level < 10 ? _lit_push(c, index + 1, 1) : _lit_push(c, index, 2));
	}
	if (name_length == 5 && !memcmp(name, "COLOR", 5) && !option)
		return (color ? _lit_push(c, color, strlen(color)) : 0);
	if (name_length == 5 && !memcmp(name, "RESET", 5) && !option)
		return (color ? _lit_push(c, GENESIS_RESET, strlen(GENESIS_RESET)) : 0);
	for (size_t i = 0; i < sizeof(g_elements) / sizeof(*g_elements); i++)
	{
		if (strlen(g_elements[i].name) != name_length
			|| memcmp(g_elements[i].name, name, name_length))
			continue ;
		if (option && !g_elements[i].option)
			return (EINVAL);
		kind = g_elements[i].kind;
		if (kind == LOG_SEG_ERRNO_INT
			&& _errno_kind(option, option_length, &kind))
			return (EINVAL);
		c->has_msg |= kind == LOG_SEG_MSG;
		if (kind != LOG_SEG_TIME)
			return (_seg_push(c, kind, 0, 0));
		if (!option)
		{
			option = "%Y-%m-%d %H:%M:%S";
			option_length = strlen(option);
		}
		offset = c->text.length;
		_log_buf_append(&c->text, option, option_length);
		_log_buf_append(&c->text, "", 1);
		return (c->text.error ? c->text.error
			: _seg_push(c, LOG_SEG_TIME, offset, option_length));
	}
	return (EINVAL);
}

/** @brief Parse `format` into `c`. */
static int	_parse(
	t_log_compile	*c,
	const char		*format,
	const char		*name,
	const char		*color,
	unsigned		level
)
{
	const char	*end;
	const char	*colon;
	size_t		span;
	int			status;

	while (*format)
	{
		span = strcspn(format, "%");
		if ((status = _lit_push(c, format, span)))
			return (status);
		format += span;
		if (!*format)
			break ;
		if (format[1] == '%')
		{
			if ((status = _lit_push(c, "%", 1)))
				return (status);
			format += 2;
			continue ;
		}
		if (format[1] != '{' || !(end = strchr(format + 2, '}')))
			return (EINVAL);
		colon = memchr(format + 2, ':', (size_t)(end - format - 2));
		status = _element_push(c, format + 2,
			(size_t)((colon ? colon : end) - format - 2),
			colon ? colon + 1 : NULL, colon ? (size_t)(end - colon - 1) : 0,
			name, color, level);
		if (status)
			return (status);
		format = end + 1;
	}
	return (0);
}

/* ----| Public     |----- */

int	_log_layout_compile(
	t_log_layout	*layout,
	const char		*format,
	const char		*name,
	const char		*color,
	unsigned		level
)
{
	t_log_compile	c = {0};
	int				status;

	if (!format)
		return (EINVAL);
	status = _parse(&c, format, name, color, level);
	if (status)
	{
		_log_buf_free(&c.text);
		free(c.segs);
		return (status);
	}
	*layout = (t_log_layout){c.segs, c.count, c.text.data, c.has_msg};
	return (0);
}

void	_log_layout_free(
	t_log_layout	*layout
)
{
	free(layout->segs);
	free(layout->text);
	*layout = (t_log_layout){0};
}
