// Header

/* ----| Headers    |----- */
	/* Standard */
#include <string.h>

	/* Internal */
#include "_json.h"
	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

int	_json_tool_count_field(
	const char *const restrict _str
)
{
	int		count = 0;
	bool	_in_segment = false;
	size_t	_i = 0;

	if (GENESIS_UNLIKELY(!_str))
		return (0);

	while (_str[_i])
	{
		if (!_json_tool_is_sep(_str[_i]))
		{
			if (!_in_segment)
			{
				count++;
				_in_segment = true;
			}
			if (_str[_i] == '\\' && _str[_i + 1])
				_i++;	// escaped character: part of the segment
		}
		else
			_in_segment = false;
		_i++;
	}
	return (count);
}

char	*_json_tool_itoa(
	long long _value
)
{
	char				*result;
	bool				_sign = false;
	int					_size = (_value == 0);
	unsigned long long	_tmp;

	if (_value < 0)
	{
		_sign = true;
		_value = -(unsigned long long)_value;
		_size++;
	}
	else
		_value = (unsigned long long)_value;

	_tmp = _value;
	while (_tmp)
	{
		_size++;
		_tmp /= 10;
	}

	result = mem_alloc(_size + 1);
	if (!result)
		return NULL;

	result[_size] = '\0';

	if (_value == 0)
	{
		result[0] = '0';
		return result;
	}

	while (_value)
	{
		result[--_size] = (_value % 10) + '0';
		_value /= 10;
	}

	if (_sign)
		result[0] = '-';

	return result;
}

char	*_json_tool_unsigned_itoa(
	unsigned long long _value
)
{
	char				*result;
	unsigned long long	_dummy = _value;
	int					_size = _dummy == 0;
	char				_current;

	while (_dummy)
	{
		_size++;
		_dummy /= 10;
	}

	result = mem_alloc(sizeof(char) * (_size + 1));
	if (GENESIS_UNLIKELY(!result))
		return (NULL);

	if (GENESIS_UNLIKELY(!_value))
	{
		result[0] = '0';
		result[1] = '\0';
		return (result);
	}

	while (_value)
	{
		_current = (_value % 10) + '0';
		result[--_size] = _current;
		_value /= 10;
	}
	return (result);
}

char	**_json_tool_split(
	const char *const restrict _field
)
{
	char	**result;
	size_t	_len = strlen(_field);
	char	*_str_zone;
	size_t	_i = 0;
	size_t	_part = 0;
	size_t	_zone_offset;
	size_t	_part_len;

	// bounds: at most _len + 1 segments (empty ones included) and a NULL;
	// at most _len bytes and one NUL per segment
	result = mem_alloc(sizeof(char *) * (_len + 2) + (2 * _len + 1));
	if (GENESIS_UNLIKELY(!result))
		return (NULL);

	_str_zone = (char *)(result + (_len + 2));
	_zone_offset = 0;

	while (_field[_i])
	{
		_part_len = 0;
		result[_part] = _str_zone + _zone_offset;
		while (_field[_i] && !_json_tool_is_sep(_field[_i]))
		{
			// \. \/ \\ stand for a literal . / \ inside a key
			if (_field[_i] == '\\' && (_field[_i + 1] == '.'
					|| _field[_i + 1] == '/' || _field[_i + 1] == '\\'))
				_i++;
			result[_part][_part_len++] = _field[_i++];
		}
		result[_part][_part_len] = '\0';
		_zone_offset += _part_len + 1;
		_part++;
		if (GENESIS_LIKELY(_field[_i]))
			_i++;
	}
	result[_part] = NULL;
	return (result);
}

size_t _json_tool_array_len(
	const void *_array,
	const int _elt_size
)
{
	size_t	i = 0;

	if (GENESIS_UNLIKELY(!_array || _elt_size == 0))
		return (0);

	while (*(void * const *)((char *)_array + i * _elt_size))
		i++;

	return (i);
}
