/**
 * @file error.c
 * @brief Public wrapper for Genesis error message dispatch.
 */

/* ----| Headers    |----- */
	/* Internal */
# include "genesis/error.h"
# include "_internal_/_error.h"

/* ----| Public     |----- */

const char	*genesis_strerror(
	const t_genesis_error_module	*const	module,
	const int								code
)
{
	return (_genesis_strerror(module, code));
}
