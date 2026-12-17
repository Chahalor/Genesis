/**
 * @file toml.c
 * @brief Control program for files/toml: traversal with toml_foreach and the
 * node accessors.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/files/toml.h"

/* ----| Internals  |----- */

/**
 * @brief toml_foreach over the node at argv[1] ("" for the root): prints
 * key=value pairs ("-" for NULL) and the accessors on NULL.
 */
static int	scenario_foreach(
	int		argc,
	char	**argv
)
{
	TOML	*doc;
	TOML	*node;
	char	seen[256] = "";
	int		count = 0;

	if (argc != 2)
		return (2);
	doc = toml_load_str("%s", argv[0]);
	node = argv[1][0] ? toml_get(doc, "%s", argv[1]) : doc;
	toml_foreach(item, node)
	{
		const char	*key = toml_get_key(item);
		const char	*value = toml_get_value(item);

		count++;
		strncat(seen, key ? key : "-", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, "=", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, value ? value : "-", sizeof(seen) - strlen(seen) - 1);
		strncat(seen, ";", sizeof(seen) - strlen(seen) - 1);
	}
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	ctl_int("count", count);
	ctl_str("seen", seen);
	ctl_bool("null_safe", !toml_first(NULL) && !toml_next(NULL)
		&& !toml_get_key(NULL) && !toml_get_value(NULL));
	count = 0;
	toml_foreach(item, NULL)
		count++;
	ctl_int("null_count", count);
	ctl_end();
	toml_free(doc);
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"foreach", scenario_foreach},
	{NULL, NULL}
};

/* ----| Public     |----- */

int	main(
	int		argc,
	char	**argv
)
{
	return (ctl_main(g_scenarios, argc, argv));
}
