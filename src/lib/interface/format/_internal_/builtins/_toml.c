// Header

/* ----| Headers    |----- */
	/* Standard */
#include <limits.h>
#include <stdlib.h>

	/* Internal */
#include "../_format.h"

	/* External */
#include "../../../../files/toml.h"

/* ----| Prototypes |----- */

int	str_to_number_(
	const char	*const	s,
	int			*const	dest
);

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

/**
 * params:
 * - int -> le pretty du json
*/
char	*genesis_format_builtin_toml(
	const void	*value,
	const char	*param
)
{
	const TOML	*toml = (const TOML *)value;
	char		*result = NULL;
	int			pretty = 0;

	if (param && *param)
		str_to_number_(param, &pretty);

	result = toml_stringify((TOML *)toml, pretty);

	return (result);
}