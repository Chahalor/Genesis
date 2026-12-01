// Header

/* ----| Headers    |----- */
	/* Standard */
#include <limits.h>
#include <stdlib.h>

	/* Internal */
#include "../_format.h"

	/* External */
#include "../../../../files/json.h"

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
char	*genesis_format_builtin_json(
	const void	*value,
	const char	*param
)
{
	const JSON	*json = (JSON *)value;
	int			pretty = 0;
	char		*result = NULL;

	if (param && *param)
		str_to_number_(param, &pretty);

	result = json_stringify((JSON *)json, pretty);

	return (result);
}
