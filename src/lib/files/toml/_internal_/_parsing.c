/**
 * @file _parsing.c
 * @brief Internal TOML parser helpers.
*/
/* ----| Headers    |----- */
	/* Standard */
#include <ctype.h>
#include <string.h>
#include <stdarg.h>

	/* Internal */
#include "_toml.h"

	/* External */
	//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */

static int	_toml_parse_error(
	const char *const	line,
	const char *const	file,
	const int			line_nb,
	const int			col,
	const int			errnum
)
{
	_toml_error_set(line, file, line_nb, col > 0 ? col : 1, errnum);
	return (errnum);
}

static int	_toml_col(
	const char *const line,
	const char *const pos
)
{
	if (!line || !pos || pos < line)
		return (1);
	return ((int)(pos - line) + 1);
}

static int	_toml_only_space(
	const char *str
)
{
	while (str && *str)
	{
		if (!isspace((unsigned char)*str))
			return (0);
		str++;
	}
	return (1);
}

static int	_toml_array_is_closed(
	const char *const value
)
{
	size_t	i;
	int		depth;
	char	quote;

	i = 0;
	depth = 0;
	quote = '\0';
	while (value && value[i])
	{
		if (quote == '"' && value[i] == '\\' && value[i + 1] && value[i + 1] != '\n')
			i++;
		else if (quote && (value[i] == quote || value[i] == '\n'))
			quote = '\0';	// TOML strings are single-line: a newline ends an unterminated one
		else if (!quote && (value[i] == '"' || value[i] == '\''))
			quote = value[i];
		else if (!quote && value[i] == '[')
			depth++;
		else if (!quote && value[i] == ']' && --depth <= 0)
			return (1);
		i++;
	}

	return (0);
}

static char	*_toml_trim(
	char *str
)
{
	char	*end;

	while (*str && isspace((unsigned char)*str))
		str++;

	end = str + strlen(str);
	while (end > str && isspace((unsigned char)end[-1]))
		end--;

	*end = '\0';
	return (str);
}

static void	_toml_strip_comment(
	char *const line
)
{
	int		in_quote = 0;
	char	quote = 0;
	size_t	i = 0;

	while (line[i])
	{
		if ((line[i] == '"' || line[i] == '\'') && (i == 0 || line[i - 1] != '\\'))
		{
			if (!in_quote)
			{
				in_quote = 1;
				quote = line[i];
			}
			else if (line[i] == quote)
				in_quote = 0;
		}

		if (!in_quote && line[i] == '#')
		{
			line[i] = '\0';
			return ;
		}

		i++;
	}
}

static int	_toml_validate_quoted(
	const char *const	value,
	int *const			col
)
{
	const char	quote = value[0];
	size_t		i = 1;

	while (value[i])
	{
		if (quote == '"' && value[i] == '\\')
		{
			i++;
			if (!value[i])
			{
				*col = (int)i + 1;
				return (TOML_ERROR_UNTERMINATED_STRING);
			}
			if (value[i] == 'u' || value[i] == 'U')
			{
				const size_t	digits = value[i] == 'u' ? 4 : 8;
				size_t			j = 1;

				while (j <= digits)
				{
					if (!isxdigit((unsigned char)value[i + j]))
					{
						*col = (int)(i + j + 1);
						return (TOML_ERROR_INVALID_ESCAPE);
					}
					j++;
				}
				i += digits;
			}
			else if (!strchr("btnfr\"\\", value[i]))
			{
				*col = (int)i + 1;
				return (TOML_ERROR_INVALID_ESCAPE);
			}
		}
		else if (value[i] == quote)
		{
			if (!_toml_only_space(value + i + 1))
			{
				*col = (int)i + 2;
				return (TOML_ERROR_INVALID_STRING);
			}
			return (TOML_ERROR_NONE);
		}
		i++;
	}
	*col = 1;
	return (TOML_ERROR_UNTERMINATED_STRING);
}

static char	*_toml_dup_unquoted(
	const char *value
)
{
	t_toml_str	result = {0};
	size_t		i;
	char		quote;
	int			errnum;

	value = _toml_trim((char *)value);
	quote = *value;
	if (quote != '"' && quote != '\'')
		return (setting->dup(value, strlen(value) + 1));

	i = 1;
	while (value[i] && value[i] != quote)
	{
		if (quote == '"' && value[i] == '\\' && value[i + 1])
		{
			i++;
			if (value[i] == 'n')
				errnum = _toml_str_append_char(&result, '\n');
			else if (value[i] == 't')
				errnum = _toml_str_append_char(&result, '\t');
			else
				errnum = _toml_str_append_char(&result, value[i]);
		}
		else
			errnum = _toml_str_append_char(&result, value[i]);
		if (GENESIS_UNLIKELY(errnum != error_none))
		{
			setting->free(result.content);
			return (NULL);
		}
		i++;
	}
	if (!result.content)
		return (setting->dup("", 1));
	return (result.content);
}

static inline int	_toml_value_is_bool(
	const char *const s
)
{
	if (s[0] == 'F' || s[0] == 'T' || s[0] == 'f' || s[0] == 't')
		return (!strcmp(s + 1, "rue") || !strcmp(s + 1, "alse"));
	else
		return (false);
}

static int	_toml_is_datetime(
	const char *const value
)
{
	const size_t	len = strlen(value);

	// shortcut: checks the shape (YYYY-MM-DD or HH:MM prefix, date/time charset), not field ranges
	if (!(len >= 10 && isdigit((unsigned char)value[0]) && isdigit((unsigned char)value[3])
			&& value[4] == '-' && value[7] == '-')
		&& !(len >= 5 && isdigit((unsigned char)value[0]) && isdigit((unsigned char)value[1])
			&& value[2] == ':'))
		return (0);
	return (strspn(value, "0123456789-:.+TtZz ") == len);
}

static int	_toml_is_number(
	const char *value,
	int *const is_float
)
{
	static const char	*specials[] = {"inf", "+inf", "-inf", "nan", "+nan", "-nan", NULL};
	size_t				i;
	int					has_digit = 0;

	*is_float = 0;
	for (i = 0; specials[i]; i++)
		if (!strcmp(value, specials[i]))
			return (*is_float = 1);
	if (value[0] == '0' && value[1] && strchr("xob", value[1]))
		return (value[2] && strspn(value + 2, value[1] == 'x'
				? "0123456789abcdefABCDEF_" : value[1] == 'o' ? "01234567_" : "01_")
			== strlen(value + 2));
	for (i = 0; value[i]; i++)
	{
		if (isdigit((unsigned char)value[i]))
			has_digit = 1;
		else if (value[i] == '.' || value[i] == 'e' || value[i] == 'E')
			*is_float = 1;
		else if (value[i] != '-' && value[i] != '+' && value[i] != '_')
			return (0);
	}
	return (has_digit);
}

/** @return The token type of `value`, or `-1` for an unquoted word TOML does not accept. */
static int	_toml_value_type(
	const char *value
)
{
	int	is_float;

	value = _toml_trim((char *)value);
	if (*value == '"' || *value == '\'')
		return (toml_tok_str);
	else if (*value == '[')
		return (toml_tok_array);
	else if (_toml_value_is_bool(value))
		return (toml_tok_bool);
	else if (_toml_is_datetime(value))
		return (toml_tok_datetime);
	else if (_toml_is_number(value, &is_float))
		return (is_float ? toml_tok_float : toml_tok_int);
	return (-1);
}

static char	*_toml_join_path(
	const char *const prefix,
	const char *const key
)
{
	t_toml_str	result;

	memset(&result, 0, sizeof(result));
	if (prefix && *prefix)
	{
		_toml_str_append_n(&result, prefix, strlen(prefix));
		_toml_str_append_char(&result, '.');
	}
	_toml_str_append_n(&result, key, strlen(key));
	return (result.content);
}

static int	_toml_set_parsed_scalar(
	TOML **const toml,
	const char *const path,
	char *const value,
	const char *const line,
	const char *const file,
	const int line_nb,
	const int value_col
)
{
	char	*data = NULL;
	int		type;
	int		errnum = error_none;
	int		col;

	if (GENESIS_UNLIKELY(!*value))
		return (_toml_parse_error(line, file, line_nb, value_col, TOML_ERROR_INVALID_VALUE));

	type = _toml_value_type(value);
	if (GENESIS_UNLIKELY(type < 0))
		return (_toml_parse_error(line, file, line_nb, value_col, TOML_ERROR_INVALID_VALUE));
	if (type == toml_tok_str && (*value == '"' || *value == '\''))
	{
		errnum = _toml_validate_quoted(value, &col);
		if (GENESIS_UNLIKELY(errnum != TOML_ERROR_NONE))
			return (_toml_parse_error(line, file, line_nb, value_col + col - 1, errnum));
	}
	if (type == toml_tok_str)
		data = _toml_dup_unquoted(value);
	else
		data = setting->dup(value, strlen(value) + 1);

	if (GENESIS_UNLIKELY(!data))
		return (_toml_parse_error(line, file, line_nb, value_col, TOML_ERROR_ALLOC_FAIL));

	errnum = _toml_set_field(toml, path, data, type);
	setting->free(data);
	if (GENESIS_UNLIKELY(errnum != error_none))
		_toml_parse_error(line, file, line_nb, value_col, errnum);

	return (errnum);
}

/** Where a collected (possibly multi-line) array value comes from. */
typedef struct s_toml_array_ctx
{
	const char	*base;		// first char of the collected value (its '[')
	const char	*line;		// source line reported with an error
	const char	*file;
	int			line_nb;	// line of `base`
	int			col;		// column of `base`
}	t_toml_array_ctx;

static int	_toml_array_error(
	const t_toml_array_ctx *const ctx,
	const char *const pos,
	const int errnum
)
{
	const char	*s = ctx->base;
	const char	*line_start = NULL;
	int			line_nb = ctx->line_nb;

	for (; s < pos; s++)
	{
		if (*s == '\n')
		{
			line_nb++;
			line_start = s + 1;
		}
	}
	return (_toml_parse_error(ctx->line, ctx->file, line_nb,
			line_start ? (int)(pos - line_start) + 1 : ctx->col + (int)(pos - ctx->base),
			errnum));
}

static char	*_toml_skip_space(
	char *p
)
{
	while (*p && isspace((unsigned char)*p))
		p++;
	return (p);
}

/** @brief Parse the scalar starting at `*p`, add it to `array`, move `*p` past it. */
static int	_toml_parse_array_item(
	const t_toml_array_ctx *const ctx,
	TOML *const array,
	char **const p
)
{
	char *const	item = *p;
	char		*end = item;
	char		quote = '\0';
	char		saved;
	char		*data;
	TOML		*node;
	int			type;
	int			col;
	int			errnum;

	while (*end && (quote || !strchr(",[]\n", *end)))
	{
		if (quote == '"' && *end == '\\' && end[1] && end[1] != '\n')
			end++;
		else if (quote && *end == '\n')
			return (_toml_array_error(ctx, item, TOML_ERROR_UNTERMINATED_STRING));
		else if (quote && *end == quote)
			quote = '\0';
		else if (!quote && (*end == '"' || *end == '\''))
			quote = *end;
		end++;
	}
	if (GENESIS_UNLIKELY(quote))
		return (_toml_array_error(ctx, item, TOML_ERROR_UNTERMINATED_STRING));
	*p = end;
	while (end > item && isspace((unsigned char)end[-1]))
		end--;
	saved = *end;
	*end = '\0';
	type = _toml_value_type(item);
	if (type < 0)
		errnum = _toml_array_error(ctx, item, TOML_ERROR_INVALID_VALUE);
	else if (type == toml_tok_str
		&& (errnum = _toml_validate_quoted(item, &col)) != TOML_ERROR_NONE)
		errnum = _toml_array_error(ctx, item + col - 1, errnum);
	else
		errnum = TOML_ERROR_NONE;
	if (errnum == TOML_ERROR_NONE)
	{
		data = type == toml_tok_str ? _toml_dup_unquoted(item)
			: setting->dup(item, strlen(item) + 1);
		node = data ? _toml_new_content(NULL, type, data) : NULL;
		if (GENESIS_UNLIKELY(!node))
		{
			setting->free(data);
			errnum = _toml_array_error(ctx, item, TOML_ERROR_ALLOC_FAIL);
		}
		else if ((errnum = _toml_add_child(array, node)) != error_none)
			_toml_array_error(ctx, item, errnum);
	}
	*end = saved;
	return (errnum);
}

/**
 * @brief Parse array elements after the '[' at `open` into `array`.
 * @details Nested arrays recurse; `*end` is set past the matching ']'.
 */
static int	_toml_parse_array_body(
	const t_toml_array_ctx *const ctx,
	TOML *const array,
	char *const open,
	char **const end
)
{
	char	*p = _toml_skip_space(open + 1);
	TOML	*child;
	int		errnum;

	while (*p != ']')
	{
		if (!*p)
			return (_toml_array_error(ctx, open, TOML_ERROR_UNTERMINATED_ARRAY));
		if (*p == ',')
			return (_toml_array_error(ctx, p, TOML_ERROR_INVALID_ARRAY));
		if (*p == '[')
		{
			child = _toml_new_content(NULL, toml_tok_array, NULL);
			if (GENESIS_UNLIKELY(!child))
				return (_toml_array_error(ctx, p, TOML_ERROR_ALLOC_FAIL));
			errnum = _toml_parse_array_body(ctx, child, p, &p);
			if (errnum == error_none && (errnum = _toml_add_child(array, child)) != error_none)
				_toml_array_error(ctx, p, errnum);
			if (GENESIS_UNLIKELY(errnum != error_none))
			{
				_toml_free_content(child);
				return (errnum);
			}
		}
		else if ((errnum = _toml_parse_array_item(ctx, array, &p)) != error_none)
			return (errnum);
		p = _toml_skip_space(p);
		if (*p == ',')
			p = _toml_skip_space(p + 1);
		else if (*p && *p != ']')
			return (_toml_array_error(ctx, p, TOML_ERROR_INVALID_ARRAY));
	}
	*end = p + 1;
	return (error_none);
}

static int	_toml_set_parsed_array(
	TOML **const toml,
	const char *const path,
	char *const value,
	const t_toml_array_ctx *const ctx
)
{
	TOML	*array = _toml_new_content(NULL, toml_tok_array, NULL);
	char	*end;
	int		errnum;

	if (GENESIS_UNLIKELY(!array))
		return (_toml_array_error(ctx, value, TOML_ERROR_ALLOC_FAIL));
	errnum = _toml_parse_array_body(ctx, array, value, &end);
	if (errnum == error_none && !_toml_only_space(end))
		errnum = _toml_array_error(ctx, _toml_skip_space(end), TOML_ERROR_INVALID_ARRAY);
	if (errnum == error_none && (errnum = _toml_set_node(toml, path, array, toml_tok_array)) != error_none)
		_toml_array_error(ctx, value, errnum);
	_toml_free_content(array);
	return (errnum);
}

/** @brief Append the following lines (comments stripped, columns kept) until the array closes. */
static int	_toml_collect_array_value(
	t_toml_str *const	out,
	char **const		line,
	char **const		next,
	int *const			line_nb
)
{
	int	errnum;

	while (*next && !_toml_array_is_closed(out->content))
	{
		*line = *next + 1;
		(*line_nb)++;
		*next = strchr(*line, '\n');
		if (*next)
			**next = '\0';
		_toml_strip_comment(*line);
		errnum = _toml_str_append_char(out, '\n');
		if (GENESIS_UNLIKELY(errnum != error_none))
			return (errnum);
		errnum = _toml_str_append_n(out, *line, strlen(*line));
		if (GENESIS_UNLIKELY(errnum != error_none))
			return (errnum);
	}
	return (error_none);
}

/**
 * @brief Report the untouched source line of the current error.
 * @details The parser cuts its working copy in place, so the line recorded
 * at the error site may be truncated (e.g. at the key's '=').
 */
static void	_toml_error_use_source(
	const char *src
)
{
	t_toml_error *const	error = _toml_error();
	const char			*end;
	char				*copy;
	size_t				len;
	int					n;

	if (!src || error->line < 1)
		return ;
	for (n = 1; src && n < error->line; n++)
	{
		src = strchr(src, '\n');
		if (src)
			src++;
	}
	if (!src)
		return ;
	end = strchr(src, '\n');
	len = end ? (size_t)(end - src) : strlen(src);
	copy = setting->alloc(len + 1);
	if (GENESIS_UNLIKELY(!copy))
		return ;
	memcpy(copy, src, len);
	copy[len] = '\0';
	for (n = 0; copy[n]; n++)
		if (copy[n] == '\t')
			copy[n] = ' ';	// one column per char, so the marker lines up
	setting->free(error->str_line);
	error->str_line = copy;
}

/* ----| Public     |----- */

int	_toml_parse_string(
	TOML **const toml,
	const char *const str,
	const char *const file
)
{
	char	*copy;
	char	*line;
	char	*next;
	char	*current_table;
	int		line_nb;
	int		errnum;

	if (GENESIS_UNLIKELY(!toml || !str))
		return (_toml_parse_error(NULL, file, 0, 1, TOML_ERROR_INVALID_ARG));

	copy = setting->dup(str, strlen(str) + 1);
	if (GENESIS_UNLIKELY(!copy))
		return (_toml_parse_error(NULL, file, 0, 1, TOML_ERROR_ALLOC_FAIL));

	_toml_error_set(NULL, NULL, 0, 0, TOML_ERROR_NONE);
	current_table = NULL;
	errnum = error_none;
	line = copy;
	line_nb = 1;
	while (line)
	{
		char	*trimmed;
		char	*eq;

		next = strchr(line, '\n');
		if (next)
			*next = '\0';
		_toml_strip_comment(line);
		trimmed = _toml_trim(line);
		if (!*trimmed)
		{
			line = next ? next + 1 : NULL;
			line_nb++;
			continue ;
		}

		if (*trimmed == '[')
		{
			char	*end = strchr(trimmed, ']');
			char	saved_end;

			if (!end)
			{
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, trimmed),
						TOML_ERROR_INVALID_TABLE);
				break ;
			}
			if (GENESIS_UNLIKELY(!_toml_only_space(end + 1)))
			{
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, end + 1),
						TOML_ERROR_INVALID_TABLE);
				break ;
			}

			saved_end = *end;
			*end = '\0';
			setting->free(current_table);
			trimmed = _toml_trim(trimmed + 1);
			if (GENESIS_UNLIKELY(!*trimmed))
			{
				*end = saved_end;
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, trimmed),
						TOML_ERROR_INVALID_TABLE);
				current_table = NULL;
				break ;
			}
			current_table = setting->dup(trimmed, strlen(trimmed) + 1);
			if (GENESIS_UNLIKELY(!current_table))
			{
				*end = saved_end;
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, trimmed),
						TOML_ERROR_ALLOC_FAIL);
				break ;
			}

			if (GENESIS_UNLIKELY(_toml_get_field(*toml, current_table, -1)))
			{
				*end = saved_end;
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, trimmed),
						TOML_ERROR_DUPLICATE_TABLE);
				break ;
			}
			*end = saved_end;
			errnum = _toml_set_field(toml, current_table, NULL, toml_tok_table);
			if (GENESIS_UNLIKELY(errnum != error_none))
			{
				_toml_parse_error(line, file, line_nb,
					_toml_col(line, trimmed), errnum);
				break ;
			}

			line = next ? next + 1 : NULL;
			line_nb++;
			continue ;
		}

		eq = strchr(trimmed, '=');
		if (!eq)
		{
			errnum = _toml_parse_error(line, file, line_nb,
					_toml_col(line, trimmed), TOML_ERROR_UNEXPECTED_TOKEN);
			break ;
		}

		*eq = '\0';
		{
			char	*key = _toml_trim(trimmed);
			char	*value = _toml_trim(eq + 1);
			char	*path = NULL;
			int		value_col;
			int		value_line_nb;
			char	*value_line;

			if (GENESIS_UNLIKELY(!*key))
			{
				*eq = '=';
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, trimmed),
						TOML_ERROR_EMPTY_KEY);
				break ;
			}
			if (GENESIS_UNLIKELY(!*value))
			{
				*eq = '=';
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, eq + 1),
						TOML_ERROR_INVALID_VALUE);
				break ;
			}
			value_col = _toml_col(line, value);
			value_line_nb = line_nb;
			value_line = line;
			path = _toml_join_path(current_table, key);
			if (GENESIS_UNLIKELY(!path))
			{
				*eq = '=';
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, key),
						TOML_ERROR_ALLOC_FAIL);
				break ;
			}
			if (GENESIS_UNLIKELY(_toml_get_field(*toml, path, -1)))
			{
				*eq = '=';
				errnum = _toml_parse_error(line, file, line_nb,
						_toml_col(line, key),
						TOML_ERROR_DUPLICATE_KEY);
				setting->free(path);
				break ;
			}

			*eq = '=';
			if (_toml_value_type(value) == toml_tok_array)
			{
				t_toml_str	array_value = {0};

				errnum = _toml_str_append_n(&array_value, value, strlen(value));
				if (GENESIS_UNLIKELY(errnum == error_none))
					errnum = _toml_collect_array_value(&array_value,
							&line, &next, &line_nb);
				if (GENESIS_UNLIKELY(errnum != error_none))
					_toml_parse_error(line, file, line_nb, value_col,
						TOML_ERROR_ALLOC_FAIL);
				else
					errnum = _toml_set_parsed_array(toml, path,
							array_value.content, &(t_toml_array_ctx){
								.base = array_value.content, .line = value_line,
								.file = file, .line_nb = value_line_nb,
								.col = value_col});
				setting->free(array_value.content);
			}
			else
				errnum = _toml_set_parsed_scalar(toml, path, value, line, file,
						line_nb, value_col);

			setting->free(path);
			if (GENESIS_UNLIKELY(errnum != error_none))
				break ;
		}

		line = next ? next + 1 : NULL;
		line_nb++;
	}

	setting->free(current_table);
	setting->free(copy);
	if (errnum != error_none)
		_toml_error_use_source(str);

	return (errnum);
}

TOML	*_toml_load_file(
	const char *const restrict path
)
{
	FILE	*file;
	long	size;
	char	*buffer;
	TOML	*result;

	file = fopen(path, "rb");
	if (GENESIS_UNLIKELY(!file))
	{
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_INVALID_FILE);
		return (NULL);
	}

	if (fseek(file, 0, SEEK_END) != 0)
	{
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_SYSCALL_FAIL);
		fclose(file);
		return (NULL);
	}

	size = ftell(file);
	if (size < 0 || fseek(file, 0, SEEK_SET) != 0)
	{
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_SYSCALL_FAIL);
		fclose(file);
		return (NULL);
	}

	buffer = setting->alloc((size_t)size + 1);
	if (GENESIS_UNLIKELY(!buffer))
	{
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_ALLOC_FAIL);
		fclose(file);
		return (NULL);
	}

	if (size && fread(buffer, 1, (size_t)size, file) != (size_t)size)
	{
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_SYSCALL_FAIL);
		setting->free(buffer);
		fclose(file);
		return (NULL);
	}

	fclose(file);
	buffer[size] = '\0';
	result = toml_new();
	if (GENESIS_UNLIKELY(!result))
		_toml_error_set(NULL, path, 0, 0, TOML_ERROR_ALLOC_FAIL);
	else if (GENESIS_UNLIKELY(_toml_parse_string(&result, buffer, path) != error_none))
	{
		toml_unload(result);
		result = NULL;
	}
	setting->free(buffer);
	return (result);
}

TOML	*_toml_load_str(
	const char *const restrict format,
	va_list *const args
)
{
	t_toml_str	str = {0};
	TOML		*result;

	if (GENESIS_UNLIKELY(_toml_fill_format(format, &str, args) != error_none))
	{
		_toml_error_set(NULL, NULL, 0, 0, TOML_ERROR_ALLOC_FAIL);
		setting->free(str.content);
		return (NULL);
	}

	result = toml_new();
	if (GENESIS_UNLIKELY(!result))
	{
		_toml_error_set(NULL, NULL, 0, 0, TOML_ERROR_ALLOC_FAIL);
		setting->free(str.content);
		return (NULL);
	}

	else if (GENESIS_UNLIKELY(_toml_parse_string(&result, str.content, NULL) != error_none))
	{
		toml_unload(result);
		result = NULL;
	}

	setting->free(str.content);
	return (result);
}
