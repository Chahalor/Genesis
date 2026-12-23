// Header

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <limits.h>

	/* Internal */
#include "_json.h"

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

int	_json_get(
	JSON *const restrict _json,
	const char *const restrict _format,
	va_list *const restrict _args,
	void *restrict *const restrict _result
)
{
	t_json_str	_field = {0};
	int			errnum = error_none;

	_field.content = mem_alloc(sizeof(char) * GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE);
	if (GENESIS_UNLIKELY(!_field.content))
	{
		errnum = error_alloc_fail;
		goto error;
	}
	_field.size = GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE;

	errnum = _json_fill_format(_format, &_field, _args);
	if (GENESIS_UNLIKELY(errnum != error_none))
		goto error;

	*_result = _json_access_field(_json, _field.content, -1);

error:
	mem_free(_field.content);
	return (errnum);
}
int	_json_get_integer(
	JSON *const restrict _json,
	const char *const restrict _format,
	va_list *const restrict _args,
	unsigned long long *const _unsigned,
	long long *const _signed
)
{
	t_json_str			_field = {0};
	const t_json		*_node;
	const char			*_digit;
	unsigned long long	_value = 0;
	int					_negative;
	int					errnum;

	_field.content = mem_alloc(sizeof(char) * GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE);
	if (GENESIS_UNLIKELY(!_field.content))
		return (ENOMEM);
	_field.size = GENESIS_INTERFACE_JSON_STRING_ALLOC_SIZE;
	if (GENESIS_UNLIKELY(_json_fill_format(_format, &_field, _args) != error_none))
	{
		mem_free(_field.content);
		return (ENOMEM);
	}
	_node = _json_get_field(_json, _field.content, -1);
	mem_free(_field.content);
	if (!_node)
		return (ENOENT);
	if (!(_node->type & (json_tok_nbr | json_tok_unbr)) || !_node->data)
		return (EDOM);

	_digit = _node->data;
	_negative = (*_digit == '-');
	if (*_digit == '-' || *_digit == '+')
		_digit++;
	if (!*_digit || (_negative && _unsigned))
		return (EDOM);
	errnum = error_none;
	for (; *_digit; _digit++)
	{
		if (*_digit < '0' || *_digit > '9')
			return (EDOM);
		if (_value > (ULLONG_MAX - (unsigned long long)(*_digit - '0')) / 10)
			errnum = ERANGE;	// keep scanning: 1e999 is EDOM, not ERANGE
		else
			_value = _value * 10 + (unsigned long long)(*_digit - '0');
	}
	if (errnum)
		return (errnum);

	if (_unsigned)
		*_unsigned = _value;
	else if (_negative && _value > (unsigned long long)LLONG_MAX + 1)
		return (ERANGE);
	else if (!_negative && _value > (unsigned long long)LLONG_MAX)
		return (ERANGE);
	else if (_negative)
		*_signed = _value ? -(long long)(_value - 1) - 1 : 0;
	else
		*_signed = (long long)_value;
	return (error_none);
}
