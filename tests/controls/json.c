/**
 * @file json.c
 * @brief Control program for files/json (tree copy through json_set_*).
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/files/json.h"
#include "genesis/memory.h"
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

/** @brief Blocks obtained minus blocks released through G_SETTINGS. */
static long	g_live;
/** @brief Allocations still allowed to succeed; negative means unlimited. */
static long	g_budget = -1;

static void	*counted_alloc(
	size_t	size
)
{
	void	*ptr;

	if (g_budget == 0)
		return (NULL);
	if (g_budget > 0)
		g_budget--;
	ptr = malloc(size);
	if (ptr)
		g_live++;
	return (ptr);
}

static void	counted_free(
	void	*ptr
)
{
	if (ptr)
		g_live--;
	free(ptr);
}

/**
 * @brief Copy a parsed value into field "a" through json_set_obj or
 * json_set_array.
 * @details argv[0]: obj | array; argv[1]: JSON text of the value; argv[2]
 * (optional): initial document, {"a": null} by default. Prints
 * the status, the compact stringified document and the blocks still
 * allocated once both trees are unloaded (the exit-time mem_free_all would
 * hide them from Valgrind). A first mem_alloc/mem_free pair sets up the
 * memory manager before counting starts.
 */
static int	scenario_set(
	int		argc,
	char	**argv
)
{
	JSON	*doc;
	JSON	*value;
	char	*text;

	if (argc != 2 && argc != 3)
		return (2);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	mem_free(mem_alloc(1));
	g_live = 0;
	doc = json_load_str(argc == 3 ? argv[2] : "{\"a\": null}");
	value = json_load_str(argv[1]);
	if (!doc || !value)
		return (2);
	ctl_begin();
	if (strcmp(argv[0], "obj") == 0)
		ctl_int("status", json_set_obj(doc, "a", value));
	else
		ctl_int("status", json_set_array(doc, "a", value));
	text = json_stringify(doc, 0);
	ctl_str("document", text);
	mem_free(text);
	json_unload(value);
	json_unload(doc);
	ctl_int("leaked_blocks", g_live);
	ctl_end();
	return (0);
}

/** @brief Run json_set_obj or json_set_array on fresh trees under a budget. */
static int	set_with_budget(
	const char	*kind,
	const char	*text,
	const char	*initial,
	long		budget,
	char		**before,
	char		**result
)
{
	JSON	*doc;
	JSON	*value;
	int		status;

	doc = json_load_str(initial);
	value = json_load_str(text);
	if (!doc || !value)
		return (-1);
	*before = json_stringify(doc, 0);
	g_budget = budget;
	if (strcmp(kind, "obj") == 0)
		status = json_set_obj(doc, "a", value);
	else
		status = json_set_array(doc, "a", value);
	g_budget = -1;
	*result = json_stringify(doc, 0);
	json_unload(value);
	json_unload(doc);
	return (status);
}

/**
 * @brief Fail the n-th allocation of a json_set_* copy, for n = 0, 1, ...
 * until the copy succeeds.
 * @details argv[0]: obj | array; argv[1]: JSON text of the value; argv[2]
 * (optional): initial document, {"a": null} by default. Every failing run
 * must report an error, leave the document unchanged and free everything;
 * the first run that succeeds prints its document.
 */
static int	scenario_set_alloc_failures(
	int		argc,
	char	**argv
)
{
	char	*before;
	char	*text;
	long	budget;
	char	*document;
	int		status;
	int		clean;
	int		atomic;

	if (argc != 2 && argc != 3)
		return (2);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	mem_free(mem_alloc(1));
	clean = 1;
	atomic = 1;
	budget = 0;
	document = NULL;
	do
	{
		g_live = 0;
		before = NULL;
		text = NULL;
		status = set_with_budget(argv[0], argv[1],
				argc == 3 ? argv[2] : "{\"a\": null}", budget, &before, &text);
		if (status == -1)
			return (2);
		if (status == 0 && text)
			document = strdup(text);
		else if (!before || !text || strcmp(before, text) != 0)
			atomic = 0;
		mem_free(before);
		mem_free(text);
		if (g_live != 0)
			clean = 0;
		budget++;
	}	while (status != 0 && budget < 1000);
	ctl_begin();
	ctl_bool("no_leak", clean);
	ctl_bool("failures_atomic", atomic);
	ctl_bool("failures_seen", budget > 1);
	ctl_str("document", document);
	ctl_end();
	free(document);
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"set", scenario_set},
	{"set_alloc_failures", scenario_set_alloc_failures},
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
