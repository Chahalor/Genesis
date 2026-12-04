// Header

/* ----| Headers    |----- */
	/* Standard */
#include <limits.h>
#include <stdlib.h>

	/* Internal */
#include "genesis/interface/format/_internal_/_format.h"

	/* External */
#include "genesis/files/json.h"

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
char	*genesis_format_builtin_json(
	const void	*value,
	const char	*param
)
{
	const JSON	*json = (JSON *)value;
	int			pretty = 0;
	char		*result = NULL;

	if (param && *param)
		_format_str_to_number(param, &pretty);

	result = json_stringify((JSON *)json, pretty);

	return (result);
}
