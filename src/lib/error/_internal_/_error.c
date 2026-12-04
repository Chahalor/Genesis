/**
 * @file _error.c
 * @brief Genesis error message dispatch through module descriptors.
 */

/* ----| Headers    |----- */
	/* Standard */
# include <stddef.h>

	/* Internal */
# include "_error.h"

/* ----| Public     |----- */

const char	*_genesis_strerror(
	const t_genesis_error_module	*const	module,
	const int								code
)
{
	if (!module || !module->name || !module->describe)
		return ("Unknown Genesis module");

	return (module->describe(code));
}
