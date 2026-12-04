// Header

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

	/* Internal */
#include "genesis/interface/format/_internal_/_format.h"
#include "genesis/interface/format.h"
#include "genesis/standards/formating.h"

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/** @brief Compare a requested name with a sorted builtin color entry. */
static int	_compare_bltn_color(
	const void	*key,
	const void	*entry
)
{
	return (strcmp(key, ((const t_bltn_color *)entry)->name));
}

static int	_parse_rgb(
	const char		*rgb,
	char			*result,
	const size_t	s_result
)
{
	const char	*cursor;
	char		*end;
	long		component;
	size_t		index;
	size_t		length;
	int			colors[3];

	if (!rgb || !result || s_result == 0 || rgb[0] != '[')
		return (-1);

	cursor = rgb + 1;
	for (index = 0; index < 3; ++index)
	{
		while (isspace((unsigned char)*cursor))
			++cursor;
		if (!isdigit((unsigned char)*cursor))
			return (-1);

		component = strtol(cursor, &end, 10);
		if (component > 255)
			return (-1);

		colors[index] = (int)component;
		cursor = end;
		while (isspace((unsigned char)*cursor))
			++cursor;
		if (index < 2)
		{
			if (*cursor != ',')
				return (-1);
			++cursor;
		}
		else if (*cursor != ']' || cursor[1] != '\0')
			return (-1);
	}

	length = genesis_sformat(result, s_result, "\033[38;2;%d;%d;%dm",
		colors[0], colors[1], colors[2]);
	if (length == SIZE_MAX || length >= s_result)
		return (-1);
	return (0);
}

static int	_hex_value(
	const char c
)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	return (-1);
}

static int	_parse_hexa(
	const char		*hexa,
	char			*result,
	const size_t	s_result
)
{
	int	rgb[3] = {0};
	int	value;
	size_t	len;
	size_t	i;

	if (!hexa || !result || s_result == 0)
		return (-1);

	result[0] = '\0';

	if (hexa[0] != '#' || strlen(hexa) != 7)
		return (-1);

	for (i = 0; i < 6; ++i)
	{
		value = _hex_value(hexa[i + 1]);
		if (value == -1)
			return (-1);
		rgb[i / 2] = rgb[i / 2] * 16 + value;
	}

	len = genesis_sformat(
		result,
		s_result,
		"\033[38;2;%d;%d;%dm",
		rgb[0], rgb[1], rgb[2]
	);

	if (len == SIZE_MAX || len >= s_result)
	{
		result[0] = '\0';
		return (-1);
	}

	return (0);
}

static int	_parse_bltn(
	const char			*bltn,
	const t_bltn_color	*builtins,
	const size_t			count,
	char				*result,
	const size_t		s_result
)
{
	const t_bltn_color	*found;
	size_t					length;

	found = bsearch(bltn, builtins, count, sizeof(*builtins), _compare_bltn_color);
	if (!found)
		return (-1);

	length = strlen(found->value);
	if (length >= s_result)
		return (-1);

	memcpy(result, found->value, length + 1);
	return (0);
}

/* ----| Public     |----- */

/**
 * format: `COLOR:NAME or CODE`
 * 
 * @example:
 * %{COLOR:RED}
 * %{COLOR:[255,16,127]}
 * %{COLOR:#5c5749}
 */
char	*genesis_format_builtin_colors(
	const char	*param
)
{
	static const t_bltn_color	builtins[] = {
		{"AQUA", GENESIS_AQUA},
		{"BEIGE", GENESIS_BEIGE},
		{"BLACK", GENESIS_BLACK},
		{"BLUE", GENESIS_BLUE},
		{"BRIGHT_BLACK", GENESIS_BRIGHT_BLACK},
		{"BRIGHT_BLUE", GENESIS_BRIGHT_BLUE},
		{"BRIGHT_CYAN", GENESIS_BRIGHT_CYAN},
		{"BRIGHT_GREEN", GENESIS_BRIGHT_GREEN},
		{"BRIGHT_MAGENTA", GENESIS_BRIGHT_MAGENTA},
		{"BRIGHT_RED", GENESIS_BRIGHT_RED},
		{"BRIGHT_WHITE", GENESIS_BRIGHT_WHITE},
		{"BRIGHT_YELLOW", GENESIS_BRIGHT_YELLOW},
		{"BROWN", GENESIS_BROWN},
		{"CORAL", GENESIS_CORAL},
		{"CRIMSON", GENESIS_CRIMSON},
		{"CYAN", GENESIS_CYAN},
		{"GOLD", GENESIS_GOLD},
		{"GRAY", GENESIS_GRAY},
		{"GREEN", GENESIS_GREEN},
		{"GREY", GENESIS_GREY},
		{"INDIGO", GENESIS_INDIGO},
		{"KHAKI", GENESIS_KHAKI},
		{"LIME", GENESIS_LIME},
		{"MAGENTA", GENESIS_MAGENTA},
		{"MAROON", GENESIS_MAROON},
		{"NAVY", GENESIS_NAVY},
		{"OLIVE", GENESIS_OLIVE},
		{"ORANGE", GENESIS_ORANGE},
		{"PINK", GENESIS_PINK},
		{"PURPLE", GENESIS_PURPLE},
		{"RED", GENESIS_RED},
		{"SALMON", GENESIS_SALMON},
		{"SILVER", GENESIS_SILVER},
		{"TEAL", GENESIS_TEAL},
		{"TURQUOISE", GENESIS_TURQUOISE},
		{"VIOLET", GENESIS_VIOLET},
		{"WHITE", GENESIS_WHITE},
		{"YELLOW", GENESIS_YELLOW}
	};
	char	*result;
	int		err;

	if (!param)
	{
		errno = EINVAL;
		return (NULL);
	}

	result = mem_alloc(20);
	if (!result)
		return (NULL);

	if (*param == '[')
		err = _parse_rgb(param, result, 20);
	else if (*param == '#')
		err = _parse_hexa(param, result, 20);
	else
		err = _parse_bltn(param, builtins, sizeof(builtins) / sizeof(builtins[0]), result, 20);

	if (err < 0)
	{
		mem_free(result);
		errno = EINVAL;
		return (NULL);
	}

	return (result);
}
