/**
 * @file error.c
 * @brief Control program for lib/error (genesis_strerror dispatch).
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/error.h"

/* ----| Internals  |----- */

static int	g_called = 0;
static int	g_last_code = 0;

static const char	*fake_describe(
	int	code
)
{
	g_called = 1;
	g_last_code = code;
	return ("fake message");
}

/**
 * @brief Describe argv[1] through a descriptor chosen by argv[0].
 * @details argv[0]: valid | null | no_name | no_describe.
 */
static int	scenario_dispatch(
	int		argc,
	char	**argv
)
{
	t_genesis_error_module			module = {
		.name = "test.fake", .describe = fake_describe};
	const t_genesis_error_module	*target = &module;
	const char						*message;

	if (argc != 2)
		return (2);
	if (strcmp(argv[0], "null") == 0)
		target = NULL;
	else if (strcmp(argv[0], "no_name") == 0)
		module.name = NULL;
	else if (strcmp(argv[0], "no_describe") == 0)
		module.describe = NULL;
	else if (strcmp(argv[0], "valid") != 0)
		return (2);
	message = genesis_strerror(target, (int)strtol(argv[1], NULL, 10));
	ctl_begin();
	ctl_str("message", message);
	ctl_bool("describe_called", g_called);
	if (g_called)
		ctl_int("forwarded_code", g_last_code);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"dispatch", scenario_dispatch},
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
