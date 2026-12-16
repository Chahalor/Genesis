// Header

/*
 * _parser.c
 *
 * Single-file JSON parser into your structs.
 *
 * Prototype:
 *   int _json_parser_file(JSON *_json);
 *
 * Notes:
 *  - No comment support
 *  - Strings: escapes are decoded to UTF-8; raw control characters, invalid
 *    escapes, \u0000 and invalid UTF-8 are rejected
 *  - null -> json_tok_null with data == NULL
 *  - bool -> json_tok_bool with data == strdup("0") or strdup("1")
 *  - numbers stored as strings in data
 *  - arrays: elements have key == NULL
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

	/* Internal */
#include "_json.h"
	/* External */
		//...

/* ----| Prototypes |----- */

static int	parse_value(
				t_json_parser *_p,
				t_json **_out,
				const char *_key
				);

/* ----| Internals  |----- */

#pragma region utils

static char	*dup_range(
	const char *_s,
	size_t _a,
	size_t _b
)
{
	size_t	_len = 0;
	char	*result;
	
	_len = (_b > _a) ?
		(_b - _a) :
		0;
	result = mem_alloc(_len + 1);
	if (GENESIS_UNLIKELY(!result))
		return (NULL);
	memcpy(result, _s + _a, _len);
	result[_len] = '\0';
	return result;
}

static int	append_child(
	t_json **head,
	t_json *child
)
{
	t_json	*_cur;

	if (GENESIS_UNLIKELY(!head || !child))
		return (json_error_arg);
	if (!*head)
	{
		*head = child;
		return (json_error_none);
	}
	_cur = *head;
	while (_cur->next)
		_cur = _cur->next;
	_cur->next = child;
	return (json_error_none);
}


static void	skip_ws(
	t_json_parser *_p
)
{
	while (_p->i < _p->len && isspace((unsigned char)_p->buf[_p->i]))
		_p->i++;
}

#pragma region parser value

/** @return	the length of the UTF-8 sequence at _s (at most _n bytes), 0 if invalid */
static size_t	utf8_sequence__(
	const unsigned char *_s,
	size_t _n
)
{
	unsigned char	_lo = 0x80;
	unsigned char	_hi = 0xBF;
	size_t			_len;

	if (_s[0] < 0x80)
		return (1);
	if (_s[0] >= 0xC2 && _s[0] <= 0xDF)
		_len = 2;
	else if (_s[0] >= 0xE0 && _s[0] <= 0xEF)
	{
		_len = 3;
		if (_s[0] == 0xE0)
			_lo = 0xA0;
		else if (_s[0] == 0xED)
			_hi = 0x9F;
	}
	else if (_s[0] >= 0xF0 && _s[0] <= 0xF4)
	{
		_len = 4;
		if (_s[0] == 0xF0)
			_lo = 0x90;
		else if (_s[0] == 0xF4)
			_hi = 0x8F;
	}
	else
		return (0);
	if (_len > _n || _s[1] < _lo || _s[1] > _hi)
		return (0);
	for (size_t _i = 2; _i < _len; _i++)
		if ((_s[_i] & 0xC0) != 0x80)
			return (0);
	return (_len);
}

/** @return	the value of the 4 hex digits at _s, -1 if invalid */
static long	hex4__(
	const char *_s
)
{
	long	_value = 0;

	for (int _i = 0; _i < 4; _i++)
	{
		const char	_c = _s[_i];

		_value <<= 4;
		if (_c >= '0' && _c <= '9')
			_value |= _c - '0';
		else if (_c >= 'a' && _c <= 'f')
			_value |= _c - 'a' + 10;
		else if (_c >= 'A' && _c <= 'F')
			_value |= _c - 'A' + 10;
		else
			return (-1);
	}
	return (_value);
}

/**
 * @brief	decode a \\uXXXX escape (and its low surrogate) at _p->buf[*_i]
 * 			(just after the 'u') into UTF-8 at _out
 * @return	the number of bytes written, 0 if invalid
 */
static size_t	parse_unicode__(
	const t_json_parser *_p,
	size_t *_i,
	char *_out
)
{
	long	_cp;
	long	_low;

	if (*_i + 4 > _p->len)
		return (0);
	_cp = hex4__(_p->buf + *_i);
	*_i += 4;
	if (_cp <= 0 || (_cp >= 0xDC00 && _cp <= 0xDFFF))
		return (0);	// \\u0000 cannot live in a C string; lone low surrogate
	if (_cp >= 0xD800 && _cp <= 0xDBFF)
	{
		if (*_i + 6 > _p->len || _p->buf[*_i] != '\\' || _p->buf[*_i + 1] != 'u')
			return (0);
		_low = hex4__(_p->buf + *_i + 2);
		if (_low < 0xDC00 || _low > 0xDFFF)
			return (0);
		*_i += 6;
		_cp = 0x10000 + ((_cp - 0xD800) << 10) + (_low - 0xDC00);
	}
	if (_cp < 0x80)
		return (_out[0] = (char)_cp, 1);
	if (_cp < 0x800)
	{
		_out[0] = (char)(0xC0 | (_cp >> 6));
		_out[1] = (char)(0x80 | (_cp & 0x3F));
		return (2);
	}
	if (_cp < 0x10000)
	{
		_out[0] = (char)(0xE0 | (_cp >> 12));
		_out[1] = (char)(0x80 | ((_cp >> 6) & 0x3F));
		_out[2] = (char)(0x80 | (_cp & 0x3F));
		return (3);
	}
	_out[0] = (char)(0xF0 | (_cp >> 18));
	_out[1] = (char)(0x80 | ((_cp >> 12) & 0x3F));
	_out[2] = (char)(0x80 | ((_cp >> 6) & 0x3F));
	_out[3] = (char)(0x80 | (_cp & 0x3F));
	return (4);
}

/**
 * @brief	parse a string body (after the opening quote) and decode it
 * 			(RFC 8259 § 7); rejects raw control characters, invalid
 * 			escapes and invalid UTF-8
 * @return	the decoded string, NULL if invalid or on allocation failure
 */
static char	*parse_string_raw(
	t_json_parser *_p
)
{
	size_t	_end = _p->i;
	size_t	_i;
	size_t	_len = 0;
	size_t	_n;
	char	*result = NULL;

	while (_end < _p->len && _p->buf[_end] != '"')
		_end += (_p->buf[_end] == '\\') ? 2 : 1;
	if (_end >= _p->len)
		return (NULL);
	// decoding never grows the text: \\uXXXX (6 bytes) gives at most 3
	result = mem_alloc(_end - _p->i + 1);
	if (GENESIS_UNLIKELY(!result))
		return (NULL);
	_i = _p->i;
	while (_i < _end)
	{
		const unsigned char	_c = (unsigned char)_p->buf[_i];

		if (_c < 0x20)
			goto invalid;
		if (_c != '\\')
		{
			_n = utf8_sequence__((const unsigned char *)_p->buf + _i, _end - _i);
			if (!_n)
				goto invalid;
			memcpy(result + _len, _p->buf + _i, _n);
			_len += _n;
			_i += _n;
			continue ;
		}
		_i += 2;
		switch (_p->buf[_i - 1])
		{
			case '"':	result[_len++] = '"'; break;
			case '\\':	result[_len++] = '\\'; break;
			case '/':	result[_len++] = '/'; break;
			case 'b':	result[_len++] = '\b'; break;
			case 'f':	result[_len++] = '\f'; break;
			case 'n':	result[_len++] = '\n'; break;
			case 'r':	result[_len++] = '\r'; break;
			case 't':	result[_len++] = '\t'; break;
			case 'u':
				if (_i > _end)
					goto invalid;
				_n = parse_unicode__(_p, &_i, result + _len);
				if (!_n || _i > _end)
					goto invalid;
				_len += _n;
				break;
			default:
				goto invalid;
		}
	}
	result[_len] = '\0';
	_p->i = _end + 1;
	return (result);

invalid:
	mem_free(result);
	return (NULL);
}

static char	*parse_number_raw(
	t_json_parser *_p
)
{
	size_t	_start =0;
	
	_start = _p->i;
	if (_p->i < _p->len && (_p->buf[_p->i] == '-' || _p->buf[_p->i] == '+'))
		_p->i++;
	while (_p->i < _p->len && isdigit((unsigned char)_p->buf[_p->i]))
		_p->i++;
	if (_p->i < _p->len && _p->buf[_p->i] == '.')
	{
		_p->i++;
		while (_p->i < _p->len && isdigit((unsigned char)_p->buf[_p->i]))
			_p->i++;
	}
	/* exponent */
	if (_p->i < _p->len && (_p->buf[_p->i] == 'e' || _p->buf[_p->i] == 'E'))
	{
		_p->i++;
		if (_p->i < _p->len && (_p->buf[_p->i] == '+' || _p->buf[_p->i] == '-'))
			_p->i++;
		while (_p->i < _p->len && isdigit((unsigned char)_p->buf[_p->i]))
			_p->i++;
	}
	if (_p->i == _start)
		return (NULL);
	return (dup_range(_p->buf, _start, _p->i));
}

static int	parse_literal(
	t_json_parser *_p,
	t_json **_out,
	const char *_key
)
{
	t_json	*_n = NULL;
	char	*_d = NULL;

	if (_p->i + 4 <= _p->len && strncmp(_p->buf + _p->i, "null", 4) == 0)
	{
		_p->i += 4;
		_n = _json_new_content(_key, json_tok_null, NULL);
		if (GENESIS_UNLIKELY(!_n))
			return (json_error_alloc);
		*_out = _n;
		return (json_error_none);
	}
	if (_p->i + 4 <= _p->len && strncmp(_p->buf + _p->i, "true", 4) == 0)
	{
		_p->i += 4;
		_d = mem_dup("true", 5);
		if (GENESIS_UNLIKELY(!_d))
			return (json_error_alloc);
		_n = _json_new_content(_key, json_tok_bool, _d);
		if (GENESIS_UNLIKELY(!_n))
		{
			mem_free(_d);
			return (json_error_alloc);
		}
		*_out = _n;
		return (json_error_none);
	}
	if (_p->i + 5 <= _p->len && strncmp(_p->buf + _p->i, "false", 5) == 0)
	{
		_p->i += 5;
		_d = mem_dup("false", 6);
		if (GENESIS_UNLIKELY(!_d))
			return (json_error_alloc);
		_n = _json_new_content(_key, json_tok_bool, _d);
		if (GENESIS_UNLIKELY(!_n))
		{
			mem_free(_d);
			return (json_error_alloc);
		}
		*_out = _n;
		return (json_error_none);
	}
	return (json_error_parsing);
}

static int	parse_array(
	t_json_parser *_p,
	t_json **_out,
	const char *_key
)
{
	t_json	*_arr = NULL;
	t_json	*_elem = NULL;
	int		_r;
	
	_arr = _json_new_content(_key, json_tok_array, NULL);
	if (GENESIS_UNLIKELY(!_arr))
		return (json_error_alloc);

	skip_ws(_p);
	if (_p->i < _p->len && _p->buf[_p->i] == ']')
	{
		_p->i++;
		*_out = _arr;
		return (json_error_none);
	}
	while (1)
	{
		skip_ws(_p);
		_elem = NULL;
		_r = parse_value(_p, &_elem, NULL);
		if (GENESIS_UNLIKELY(_r != json_error_none))
		{
			_json_free_content(_arr);
			return (_r);
		}
		else if (GENESIS_UNLIKELY(append_child(&_arr->child, _elem) != json_error_none))
		{
			_json_free_content(_arr);
			return (json_error_alloc);
		}

		skip_ws(_p);
		if (_p->i >= _p->len)
		{
			_json_free_content(_arr);
			return (json_error_parsing);
		}
		if (_p->buf[_p->i] == ',')
		{
			_p->i++;
			continue;
		}
		else if (_p->buf[_p->i] == ']')
		{
			_p->i++;
			break;
		}
		else
		{
			_json_free_content(_arr);
			return (json_error_parsing);
		}
	}
	*_out = _arr;
	return json_error_none;
}

static int	parse_object(
	t_json_parser *_p,
	t_json **_out,
	const char *key
)
{
	t_json	*obj = NULL;
	t_json	*val = NULL;
	char	*k = NULL;
	int		_r;
	
	obj = _json_new_content(key, json_tok_obj, NULL);
	if (GENESIS_UNLIKELY(!obj))
		return (json_error_alloc);
	skip_ws(_p);
	if (_p->i < _p->len && _p->buf[_p->i] == '}')
	{
		_p->i++;
		*_out = obj;
		return (json_error_none);
	}
	while (1)
	{
		skip_ws(_p);
		if (_p->i >= _p->len || _p->buf[_p->i] != '"')
		{
			_json_free_content(obj);
			return (json_error_parsing);
		}
		_p->i++;
		k = parse_string_raw(_p);
		if (GENESIS_UNLIKELY(!k))
		{
			_json_free_content(obj);
			return (json_error_parsing);
		}
		skip_ws(_p);
		if (_p->i >= _p->len || _p->buf[_p->i] != ':')
		{
			mem_free(k);
			_json_free_content(obj);
			return (json_error_parsing);
		}
		_p->i++;
		skip_ws(_p);
		val = NULL;
		_r = parse_value(_p, &val, k);
		mem_free(k);
		if (_r != json_error_none)
		{
			_json_free_content(obj);
			return (_r);
		}
		else if (append_child(&obj->child, val) != json_error_none)
		{
			_json_free_content(obj);
			return (json_error_alloc);
		}

		skip_ws(_p);
		if (_p->i >= _p->len)
		{
			_json_free_content(obj);
			return (json_error_parsing);
		}
		if (_p->buf[_p->i] == ',')
		{
			_p->i++;
			continue;
		}
		else if (_p->buf[_p->i] == '}')
		{
			_p->i++;
			break;
		}
		else
		{
			_json_free_content(obj);
			return (json_error_parsing);
		}
	}
	*_out = obj;
	return (json_error_none);
}

static int	parse_value(
	t_json_parser *_p,
	t_json **_out,
	const char *key
)
{
	char	c;
	char	*s = NULL;
	t_json	*n = NULL;

	skip_ws(_p);
	if (_p->i >= _p->len)
		return (json_error_parsing);
	c = _p->buf[_p->i];

	if (c == '{')
	{
		_p->i++;
		return (parse_object(_p, _out, key));
	}
	if (c == '[')
	{
		_p->i++;
		return (parse_array(_p, _out, key));
	}
	if (c == '"')
	{
		_p->i++;
		s = parse_string_raw(_p);
		if (GENESIS_UNLIKELY(!s))
			return (json_error_parsing);
		n = _json_new_content(key, json_tok_str, s);
		if (GENESIS_UNLIKELY(!n))
			return (mem_free(s), json_error_alloc);
		*_out = n;
		return (json_error_none);
	}
	if (c == '-' || c == '+' || isdigit((unsigned char)c))
	{
		s = parse_number_raw(_p);
		if (GENESIS_UNLIKELY(!s))
			return (json_error_parsing);
		n = _json_new_content(key, json_tok_nbr, s);
		if (GENESIS_UNLIKELY(!n))
			return (mem_free(s), json_error_alloc);
		*_out = n;
		return (json_error_none);
	}
	else
		return (parse_literal(_p, _out, key));
}

#pragma region file management

static char	*read_file_to_buffer(
	FILE *_f,
	size_t *_out_len
)
{
	long	_sz = 0;
	size_t	_got = 0;
	char	*buf = NULL;

	if (GENESIS_UNLIKELY(!_f))
		return (NULL);
	else if (GENESIS_UNLIKELY(fseek(_f, 0, SEEK_END) != 0))
		return (NULL);
	_sz = ftell(_f);
	if (GENESIS_UNLIKELY(_sz < 0))
		return (NULL);
	rewind(_f);
	buf = mem_alloc(_sz + 1);
	if (GENESIS_UNLIKELY(!buf))
		return (NULL);
	_got = fread(buf, 1, (size_t)_sz, _f);
	buf[_got] = '\0';
	if (_out_len)
		*_out_len = _got;
	return (buf);
}

/* ----| Public     |----- */

int	_json_parser_va_string(
	JSON **_json,
	const char *const restrict _str,
	va_list *const restrict _args
)
{
	t_json_str	_result = {0};
	int			errnum = error_none;

	_result.content = mem_alloc(sizeof(char) * GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE);
	if (GENESIS_UNLIKELY(!_result.content))
	{
		errnum = -error_alloc_fail;
		goto error;
	}
	_result.size = GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE;

	errnum = _json_fill_format(_str, &_result, _args);
	if (GENESIS_UNLIKELY(errnum < 0))
		goto error;

	errnum = _json_parser_string(_json, _result.content, _result.len);

error:
	mem_free(_result.content);
	return (errnum);
}

int	_json_parser_string(
	JSON **_json,
	char *_str,
	const size_t _len
)
{
	t_json			*_root;
	t_json_parser	_p;
	int				_r;

	_p = (t_json_parser){
		.buf = _str,
		.len = _len,
		.i = 0
	};
	skip_ws(&_p);
	_r = parse_value(&_p, &_root, NULL);
	if (GENESIS_UNLIKELY(_r != json_error_none))
		return (_r);
	skip_ws(&_p);
	if (_p.i < _p.len)
	{
		_json_free_content(_root);
		return (json_error_parsing);
	}
	*_json = _root;
	return (json_error_none);
}

int	_json_parser_file(
	JSON **_json,
	const char *const restrict _filename
)
{
	FILE	*_file = NULL;
	size_t	len = 0;
	char	*buf = NULL;
	int		_r = 0;

	_file = fopen(_filename, "r");
	if (GENESIS_UNLIKELY(!_file))
	{
		perror("_json_parser_file: fopen");
		return (error_alloc_fail);
	}
	buf = read_file_to_buffer(_file, &len);
	fclose(_file);
	if (GENESIS_UNLIKELY(!buf))
		return (json_error_io);
	_r = _json_parser_string(_json, buf, len);
	mem_free(buf);
	return (_r);
}

#pragma region debug

void	_json_print_tree(
	t_json *node,
	int depth
)
{
	if (!node)
		return ;

	for (int i = 0; i < depth; ++i)
		printf("    ");

	if (node->key)
		printf("key: \"%s\": ", node->key);

	switch (node->type)
	{
		case json_tok_obj:
			printf("{(child)\n");
			_json_print_tree(node->child, depth + 1);
			for (int i = 0; i < depth; ++i)
				printf("    ");
			printf("}\n");
			break;
		case json_tok_array:
			printf("[(child)\n");
			_json_print_tree(node->child, depth + 1);
			for (int i = 0; i < depth; ++i)
				printf("    ");
			printf("]\n");
			break;
		case json_tok_str:
			printf("\"%s\"\n", node->data);
			break;
		case json_tok_nbr:
			printf("%s\n", node->data);
			break;
		case json_tok_bool:
			printf("%s\n", (size_t)node->data ? "true" : "false");
			break;
		case json_tok_null:
			printf("null\n");
			break;
		default:
			printf("(unknown type)\n");
			break;
	}
	_json_print_tree(node->next, depth + 1);
}
