/**
 * @file args_extract.c
 * @brief Public API implementation for the interface/args module.
 */

/* ----| Headers    |----- */
	/* Standard */
		//...

	/* Internal */
#include "_internal_/_args.h"

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

char	args_has_param(
	const t_args_output *const _parser,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_parser || !_name))
		return (error_invalid_arg);
	else
		return (_args_output_has_param(_parser, _name));
}

char	args_has_option(
	const t_args_output *const _parser,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_parser || !_name))
		return (error_invalid_arg);
	else
		return (_args_output_has_option(_parser, _name));
}

char	args_has_sub(
	const t_args_output *const _parser,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_parser || !_name))
		return (error_invalid_arg);
	else
		return (_args_parser_has_sub(_parser, _name));
}

char	args_option_has_param(
	const t_args_output_option *const _option,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_option || !_name))
		return (error_invalid_arg);
	else
		return (_args_option_has_param(_option, _name));
}

void	*args_parser_get_param(
	const t_args_output *const output,
	const char *const name,
	size_t *const n
)
{
	if (GENESIS_UNLIKELY(!output || !name || !n))
		return (NULL);
	else
		return (_args_get_param(output, name, n));
}

void	*args_output_parser_get_param(
	const t_args_output_parser *const parser,
	const char *const name,
	size_t *const n
)
{
	if (GENESIS_UNLIKELY(!parser || !name || !n))
		return (NULL);
	else
		return (_args_output_parser_get_param(parser, name, n));
}

void	*args_output_option_get_param(
	const t_args_output_option *const option,
	const char *const name,
	size_t *const n
)
{
	if (GENESIS_UNLIKELY(!option || !name || !n))
		return (NULL);
	else
		return (_args_output_option_get_param(option, name, n));
}

char	**args_parser_get_params(
	const t_args_output *const output,
	const char *const name,
	size_t *const n
)
{
	if (n)
		*n = 0;
	if (GENESIS_UNLIKELY(!output || !name))
		return (NULL);
	return (_args_params_array(output->root->params, name, n));
}

char	**args_output_parser_get_params(
	const t_args_output_parser *const parser,
	const char *const name,
	size_t *const n
)
{
	if (n)
		*n = 0;
	if (GENESIS_UNLIKELY(!parser || !name))
		return (NULL);
	return (_args_params_array(parser->params, name, n));
}

char	**args_output_option_get_params(
	const t_args_output_option *const option,
	const char *const name,
	size_t *const n
)
{
	if (n)
		*n = 0;
	if (GENESIS_UNLIKELY(!option || !name))
		return (NULL);
	return (_args_params_array(option->params, name, n));
}

t_args_output_option	*args_parser_get_option(
	const t_args_output *const _output,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_output || !_name))
		return (NULL);
	else
		return (_args_get_option(_output, _name));
}

t_args_output_option	*	args_output_parser_get_option(
	const t_args_output_parser *const _output,
	const char *const _name
)
{
	if (GENESIS_UNLIKELY(!_output || !_name))
		return (NULL);
	else
		return (_args_output_parser_get_option(_output, _name));
}

const char	*args_active_subcommand(
	const t_args_output *_out
)
{
	if (GENESIS_UNLIKELY(!_out))
		return (NULL);
	else
		return (_args_active_subcommand(_out));
}

t_args_output_parser	*args_get_sub_output(
	const t_args_output *_out
)
{
	if (GENESIS_UNLIKELY(!_out))
		return (NULL);
	else
		return (_args_get_sub_output(_out));
}
