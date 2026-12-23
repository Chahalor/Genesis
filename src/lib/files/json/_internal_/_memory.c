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

t_json	*_json_new_content(
	const char *_key,
	int _type,
	char *_data
)
{
	t_json	*result = NULL;
	
	result = mem_alloc(sizeof(t_json));
	if (GENESIS_UNLIKELY(!result))
		return (NULL);
	result->key = NULL;
	if (_key)
	{
		result->key = mem_dup(_key, strlen(_key) + 1);
		if (GENESIS_UNLIKELY(!result->key))
		{
			mem_free(result);
			return (NULL);
		}
	}
	result->type = _type;
	result->data = _data;
	result->child = NULL;
	result->next = NULL;
	return (result);
}

void	_json_free_content(
	t_json *_target
)
{
	if (GENESIS_UNLIKELY(!_target))
		return ;
	_json_free_list(_target->child);
	if (_target->key)
		mem_free(_target->key);
	if (_target->data)
		mem_free(_target->data);
	mem_free(_target);
}

void	_json_free_list(
	t_json *_node
)
{
	t_json	*_next;

	while (_node)
	{
		_next = _node->next;
		_node->next = NULL;
		_json_free_content(_node);
		_node = _next;
	}
}

int	_json_remove_node(
	t_json **_head,
	t_json *_target
)
{
	t_json	*_curr;
	t_json	*_prev;

	if (GENESIS_UNLIKELY(!_head || !*_head || !_target))
		return (error_invalid_arg);

	_curr = *_head;
	_prev = NULL;

	while (_curr)
	{
		if (_curr == _target)
		{
			if (_prev)
				_prev->next = _curr->next;
			else
				*_head = _curr->next;

			_json_free_content(_curr);
			return (error_none);
		}
		_prev = _curr;
		_curr = _curr->next;
	}
	return (error_none);
}

int	_json_free_all(
	JSON *_target
)
{
	t_json	*_content = NULL;
	int		error = error_none;

	if (GENESIS_UNLIKELY(!_target))
		return (error_invalid_arg);
	else
		_content = _target;
	_json_free_content(_content);
	return (error);
}

/**
 * @brief	deep copy of a node and of every sibling that follows it
 * @details	siblings are walked in a loop, so only the nesting depth
 * 			recurses; on failure the partial copy is freed.
 */
t_json	*_json_clone_node(
	const t_json *_src
)
{
	t_json	*head = NULL;
	t_json	**tail = &head;
	t_json	*node;
	char	*_data;

	while (_src)
	{
		_data = NULL;
		if (_src->data)
		{
			_data = mem_dup(_src->data, strlen(_src->data) + 1);
			if (GENESIS_UNLIKELY(!_data))
				goto error;
		}
		node = _json_new_content(_src->key, _src->type, _data);
		if (GENESIS_UNLIKELY(!node))
		{
			mem_free(_data);
			goto error;
		}
		*tail = node;
		tail = &node->next;
		if (_src->child)
		{
			node->child = _json_clone_node(_src->child);
			if (GENESIS_UNLIKELY(!node->child))
				goto error;
		}
		_src = _src->next;
	}
	return (head);

error:
	_json_free_list(head);
	return (NULL);
}
