// Header

/* ----| Headers    |----- */
	/* Standard */
#include <unistd.h>
#include <stdio.h>
#include <string.h>

	/* Internal */
#include "_json.h"
	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Macros     |----- */

#define NEWLINE_AND_INDENT(_depth) \
	do { \
		_json_string_add_pretty(_depth, _pretty, result); \
	} while (0)

		// _json_string_add(result, "\n", 0);

/* ----| Internals  |----- */

/** @return	the JSON escape of _c (without the backslash), '\0' if none */
static char	_json_escape_of(
	const unsigned char _c
)
{
	switch (_c)
	{
		case '"':	return ('"');
		case '\\':	return ('\\');
		case '\b':	return ('b');
		case '\f':	return ('f');
		case '\n':	return ('n');
		case '\r':	return ('r');
		case '\t':	return ('t');
		default:	return (_c < 0x20 ? 'u' : '\0');
	}
}

/**
 * @brief	append _str to result, as an escaped JSON string (RFC 8259 § 7)
 * 			between quotes when _has_quote is set
 */
static int _json_string_add(
	t_json_str *result,
	const char *restrict _str,
	int _has_quote
)
{
	size_t	_add_len = 0;
	char	*_new = NULL;
	int		_new_size;

	if ((!_str))
	{
		_str = "null";
		_has_quote = 0;
	}

	for (size_t _i = 0; _str[_i]; _i++)
	{
		const char	_esc = _has_quote ? _json_escape_of((unsigned char)_str[_i]) : '\0';

		_add_len += !_esc ? 1 : (_esc == 'u' ? 6 : 2);
	}
	_add_len += (_has_quote ? 2 : 0);
	if (result->len + _add_len + 1 > (size_t)result->size)
	{
		_new_size = result->size
						? result->size
						: GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE;

		while (result->len + _add_len + 1 > (size_t)_new_size)
			_new_size *= 2;

		_new = mem_alloc(_new_size);
		if (GENESIS_UNLIKELY(!_new))
			return (error_alloc_fail);
		memcpy(_new, result->content, result->size);
		mem_free(result->content);
		result->content = _new;
		result->size = _new_size;
	}

	if (_has_quote)
		result->content[result->len++] = '"';
	for (size_t _i = 0; _str[_i]; _i++)
	{
		const unsigned char	_c = (unsigned char)_str[_i];
		const char			_esc = _has_quote ? _json_escape_of(_c) : '\0';

		if (!_esc)
			result->content[result->len++] = (char)_c;
		else if (_esc != 'u')
		{
			result->content[result->len++] = '\\';
			result->content[result->len++] = _esc;
		}
		else
		{
			snprintf(result->content + result->len, 7, "\\u%04x", _c);
			result->len += 6;
		}
	}
	if (_has_quote)
		result->content[result->len++] = '"';
	result->content[result->len] = '\0';
	return (error_none);
}


void	_json_string_add_pretty(
	const int _depth,
	const char *const restrict _pretty,
	t_json_str *const result
)
{
	if (!_pretty)
		return ;
	for (int i = 0; i < _depth; ++i)
		_json_string_add(result, (void *)_pretty, 0);
}

static void	_json_string_add_tree_no_pretty(
	t_json *_node,
	t_json_str *result
)
{
	if (!_node)
		return;

	if (_node->key)
	{
		_json_string_add(result, _node->key, 1);
		_json_string_add(result, ": ", 0);
	}

	switch (_node->type)
	{
		case json_tok_obj:
			_json_string_add(result, "{", 0);
			_json_string_add_tree_no_pretty(_node->child, result);
			_json_string_add(result, "}", 0);
			break;

		case json_tok_array:
			_json_string_add(result, "[", 0);
			_json_string_add_tree_no_pretty(_node->child, result);
			_json_string_add(result, "]", 0);
			break;

		case json_tok_str:
			_json_string_add(result, _node->data, 1);
			break;

		case json_tok_nbr:
			_json_string_add(result, _node->data, 0);
			break;

		case json_tok_bool:
			_json_string_add(result, (_node->data && !strcmp(_node->data, "true")) ? "true" : "false", 0);
			break;

		case json_tok_null:
			_json_string_add(result, "null", 0);
			break;
	}

	if (GENESIS_LIKELY(_node->next))
	{
		_json_string_add(result, ",", 0);
		_json_string_add_tree_no_pretty(_node->next, result);
	}
}

static void	_json_string_add_tree_pretty(
	t_json *_node,
	int _depth,
	t_json_str *result,
	char *_pretty
)
{
	if (!_node)
		return;

	_json_string_add_pretty(_depth, _pretty, result);

	if (_node->key)
	{
		_json_string_add(result, _node->key, 1);
		_json_string_add(result, ": ", 0);
	}

	switch (_node->type)
	{
		case json_tok_obj:
			if (!_node->child)
			{
				_json_string_add(result, "{}", 0);
				break;
			}
			_json_string_add(result, "{\n", 0);
			_json_string_add_tree_pretty(_node->child, _depth + 1, result, _pretty);
			_json_string_add_pretty(_depth, _pretty, result);
			_json_string_add(result, "}", 0);
			break;

		case json_tok_array:
			if (!_node->child)
			{
				_json_string_add(result, "[]", 0);
				break;
			}
			_json_string_add(result, "[\n", 0);
			_json_string_add_tree_pretty(_node->child, _depth + 1, result, _pretty);
			_json_string_add_pretty(_depth, _pretty, result);
			_json_string_add(result, "]", 0);
			break;

		case json_tok_str:
			_json_string_add(result, _node->data, 1);
			break;
		
		case json_tok_nbr:
			_json_string_add(result, _node->data, 0);
			break;

		case json_tok_bool:
			_json_string_add(result, (_node->data && !strcmp(_node->data, "true")) ? "true" : "false", 0);
			break;

		case json_tok_null:
			_json_string_add(result, "null", 0);
			break;
	}

	if (_node->next)
	{
		_json_string_add(result, ",\n", 0);
		_json_string_add_tree_pretty(_node->next, _depth, result, _pretty);
	}
	else
		_json_string_add(result, "\n", 0);
}


void	_json_string_add_tree(
	t_json *_node,
	t_json_str *result,
	const char *_pretty
)
{

	return (_pretty
			? _json_string_add_tree_pretty(_node, 0, result, (void *)_pretty)
			: _json_string_add_tree_no_pretty(_node, (void *)result)
		);
}


/* ----| Public     |----- */

char	*_json_stringify(
	JSON *_json,
	const int pretty,
	int *const restrict errnum
)
{
	t_json_str	result = {0};
	char		*_pretty = NULL;

	result.content = mem_alloc(GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE);
	if (GENESIS_UNLIKELY(!result.content))
	{
		*errnum = error_alloc_fail;
		goto error;
	}
	result.size = GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE;

	if (pretty)
	{
		_pretty = mem_alloc(sizeof(char) * (pretty + 1));
		if (GENESIS_LIKELY(_pretty))
			memset(_pretty, ' ', pretty);
		else
			*errnum = error_alloc_fail;
	}
	_json_string_add_tree(_json, &result, _pretty);
	mem_free(_pretty);

error:
	return (result.content);
}

int		_json_dump(
	JSON *const restrict _json,
	FILE *const _file,
	const int pretty
)
{
	char	*_str = NULL;
	int		_fd = -1;
	int		result = error_none;

	_fd = fileno(_file);
	if (GENESIS_UNLIKELY(_fd < 0))
	{
		result = json_error_io;
		goto cleannup;
	}

	_str = _json_stringify(_json, pretty, &result);
	if (GENESIS_UNLIKELY(!_str))
		write(_fd, "{(null)}", 9);
	else
		write(_fd, _str, strlen(_str));

cleannup:
	mem_free(_str);
	return (result);
}
