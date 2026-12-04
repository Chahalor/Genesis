/**
 * @file _memory.c
 * @brief Internal TOML allocation and cloning helpers.
*/
/* ----| Headers    |----- */
	/* Standard */
#include <string.h>

	/* Internal */
#include "_toml.h"

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

TOML	*_toml_new_content(
	const char *const key,
	const int type,
	char *const data
)
{
	TOML	*result = NULL;

	result = setting->alloc(sizeof(TOML));
	if (GENESIS_UNLIKELY(!result))
		return (NULL);

	memset(result, 0, sizeof(TOML));
	if (key)
	{
		result->key = setting->dup(key, strlen(key) + 1);
		if (GENESIS_UNLIKELY(!result->key))
		{
			setting->free(result);
			return (NULL);
		}
	}

	result->type = type;
	result->data = data;
	return (result);
}

void	_toml_free_content(
	TOML *node
)
{
	if (GENESIS_UNLIKELY(!node))
		return ;

	setting->free(node->key);
	setting->free(node->data);
	_toml_free_content(node->child);
	_toml_free_content(node->next);
	setting->free(node);
}

TOML	*_toml_clone_node(
	const TOML *const src
)
{
	TOML	*node;
	char	*data;

	if (GENESIS_UNLIKELY(!src))
		return (NULL);

	data = NULL;
	if (src->data)
	{
		data = setting->dup(src->data, strlen(src->data) + 1);
		if (GENESIS_UNLIKELY(!data))
			return (NULL);
	}

	node = _toml_new_content(src->key, src->type, data);
	if (GENESIS_UNLIKELY(!node))
	{
		setting->free(data);
		return (NULL);
	}
	else if (src->child)
	{
		node->child = _toml_clone_node(src->child);
		if (GENESIS_UNLIKELY(!node->child))
			goto error;
	}

	if (src->next)
	{
		node->next = _toml_clone_node(src->next);
		if (GENESIS_UNLIKELY(!node->next))
			goto error;
	}

	return (node);

error:
	_toml_free_content(node);
	return (NULL);
}
