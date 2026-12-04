// Header

/* ----| Headers    |----- */
	/* Standard */
#include <limits.h>
#include <stdlib.h>

	/* Internal */
#include "genesis/interface/format/_internal_/_format.h"

	/* External */
#include "genesis/files/toml.h"

/* ----| Prototypes |----- */

int	_format_str_to_number(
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
		_format_str_to_number(param, &pretty);

	result = toml_stringify((TOML *)toml, pretty);

	return (result);
}