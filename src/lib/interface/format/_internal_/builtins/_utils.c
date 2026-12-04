// Header

/* ----| Headers    |----- */
	/* Standard */
#include <limits.h>
#include <stdlib.h>

	/* Internal */
		//...

	/* External */
		//...

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

int	_format_str_to_number(
	const char	*const	s,
	int			*const	dest
)
{
	char	*end;
	long	r;

	r = strtol(s, &end, 10);
	if (*end || r < 0 || r > INT_MAX)
	{
		*dest = 0;
		return (-1);
	}
	else
	{
		*dest = (int)r;
		return (0);
	}
}
