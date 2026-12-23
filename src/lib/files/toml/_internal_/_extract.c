/**
 * @file _extract.c
 * @brief Internal TOML tree lookup helpers.
 */
/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
 
	/* Internal */
#include "_toml.h"
 
	/* External */
		//...

/* ----| Prototypes |----- */
	//...
 
/* ----| Internals  |----- */

static TOML	*_toml_get_array_index(
	TOML *node,
	const int index
)
{
	int	i = 0;

	while (node && i < index)
	{
		node = node->next;
		i++;
	}

	return (node);
}

/* ----| Public     |----- */

TOML	*_toml_find_child(
	TOML *const parent,
	const char *const key
)
{
	TOML	*node;

	if (GENESIS_UNLIKELY(!parent || !key))
		return (NULL);

	node = parent->child;
	while (node)
	{
		if (node->key && strcmp(node->key, key) == 0)
			return (node);
		node = node->next;
	}

	return (NULL);
}


TOML	*_toml_get_field(
	TOML *const toml,
	const char *const field,
	const int depth
)
{
	char	**split = NULL;
	TOML	*current = NULL;
	size_t	limit = 0;
	size_t	i = 0;

	if (GENESIS_UNLIKELY(!toml || !field))
		return (NULL);

	split = _toml_split(field);
	if (GENESIS_UNLIKELY(!split))
		return (NULL);

	limit = depth < 0 ? _toml_split_len(split) : (size_t)depth;
	current = toml;
	i = 0;
	while (current && i < limit)
	{
		if (current->type == toml_tok_array)
		{
			current = _toml_get_array_index(current->child, atoi(split[i]));
			i++;
		}
		else
		{
			current = _toml_find_child(current, split[i]);
			i++;
		}
	}

	setting->free(split);
	return (current);
}

void	*_toml_get(
	TOML *const obj,
	const char *const restrict key,
	va_list *const args
)
{
	char		*field = NULL;
	TOML		*node;
	void		*result;
	t_toml_str	str = {0};

	if (GENESIS_UNLIKELY(_toml_fill_format(key, &str, args) != error_none))
	{
		setting->free(str.content);
		return (NULL);
	}
	field = str.content;

	node = _toml_get_field(obj, field, -1);
	setting->free(field);
	if (GENESIS_UNLIKELY(!node))
		return (NULL);

	if (node->type == toml_tok_array || node->type == toml_tok_table)
		result = node;
	else
		result = node->data;

	return (result);
}

size_t	_toml_node_size(
	const TOML *const node
)
{
	size_t	size;

	if (GENESIS_UNLIKELY(!node))
		return (0);

	size = sizeof(TOML);
	if (node->key)
		size += strlen(node->key) + 1;

	if (node->data)
		size += strlen(node->data) + 1;

	size += _toml_node_size(node->child);
	size += _toml_node_size(node->next);
	return (size);
}

char	*_toml_stringify(
	TOML *toml,
	const int pretty
)
{
	t_toml_str	out = {0};

	if (toml->type == toml_tok_table)
	{
		if (GENESIS_UNLIKELY(_toml_append_table(&out, toml, NULL, pretty) != error_none))
		{
			setting->free(out.content);
			return (NULL);
		}
	}
	else if (GENESIS_UNLIKELY(_toml_append_value(&out, toml, pretty) != error_none))
	{
		setting->free(out.content);
		return (NULL);
	}

	return (out.content);
}

int	_toml_dump(
	TOML *const restrict	toml,
	FILE *const				file,
	const int				pretty
)
{
	char	*str;
	int		fd;

	fd = fileno(file);
	if (GENESIS_UNLIKELY(fd < 0))
		return (error_invalid_file);

	str = toml_stringify(toml, pretty);
	if (GENESIS_UNLIKELY(!str))
		return (error_alloc_fail);

	write(fd, str, strlen(str));
	setting->free(str);
	return (error_none);
}