/**
 * @file args_edit.c
 * @brief Public API implementation for the interface/args module.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdarg.h>

	/* Internal */
#include "genesis/interface/args.h"
#include "_internal_/_args.h"

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

int	args_parser_set_desc(
	t_args_parser *const _parser,
	const char *const _desc
)
{
	if (GENESIS_UNLIKELY(!_parser))
		return (error_invalid_arg);
	else
		return (_args_parser_set_desc(_parser, _desc));
}

int	args_param_set_desc(
	t_args_param *const _param,
	const char *const _desc
)
{
	if (GENESIS_UNLIKELY(!_param))
		return (error_invalid_arg);
	else
		return (_args_param_set_desc(_param, _desc));
}

int	args_option_set_desc(
	t_args_option *const _option,
	const char *const _desc
)
{
	if (GENESIS_UNLIKELY(!_option))
		return (error_invalid_arg);
	else
		return (_args_option_set_desc(_option, _desc));
}

void	args_option_add_spec(
	t_args_option	*const	opt,
	const int				specs
)
{
	if (GENESIS_UNLIKELY(!opt))
		return ;

	_args_option_add_spec(opt, specs);
}
