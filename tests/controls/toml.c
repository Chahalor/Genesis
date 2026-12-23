/**
 * @file toml.c
 * @brief Control program for files/toml (parsing, stringify, error report,
 * traversal with toml_foreach and the node accessors).
 * @details The `load` scenario parses argv[0] with toml_load_str("%s") and
 * prints whether it loaded, the compact stringified document, and on
 * failure the error message and the full toml_error_dump report (written
 * to a memory stream, so it never takes the terminal layout).
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/files/toml.h"
#include "genesis/memory.h"

/* ----| Internals  |----- */

static int	scenario_load(
	int		argc,
	char	**argv
)
{
	TOML	*doc;
	char	*text;
	char	*dump;
	size_t	dump_len;
	FILE	*stream;

	if (argc != 1)
		return (2);
	doc = toml_load_str("%s", argv[0]);
	text = doc ? toml_stringify(doc, 0) : NULL;
	ctl_begin();
	ctl_bool("loaded", doc != NULL);
	ctl_str("text", text);
	if (!doc)
	{
		ctl_str("error", toml_strerror());
		dump = NULL;
		dump_len = 0;
		stream = open_memstream(&dump, &dump_len);
		if (stream)
		{
			toml_error_dump(stream);
			fclose(stream);
		}
		ctl_str("dump", dump);
		free(dump);
	}
	ctl_end();
	mem_free(text);
	if (doc)
		toml_unload(doc);
	return (0);
}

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
	{"load", scenario_load},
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
