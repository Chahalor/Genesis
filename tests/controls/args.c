/**
 * @file args.c
 * @brief Control program for interface/args (CLI definition and parsing).
 * @details The `parse` scenario builds one fixed, representative CLI and
 * parses the arguments given after the scenario name; the other scenarios
 * cover construction, error strings and NULL arguments.
 *
 * Fixed CLI (see build_demo_cli):
 * @code
 * demo [-v|--verbose] [-o|--output <file>] [-t|--tag <name>...] [-g|--global]
 *      <input> [<rest>...]
 * demo build [-j|--jobs <n>] <target>
 * @endcode
 * `--global` carries args_opt_spec_hinerit, so `build` inherits it.
 * The explicit getters are used: the args_get_option/args_get_param
 * dispatch macros do not accept const-qualified handles.
 * The output is printed even when parsing failed: the options that follow
 * an error stay parsed.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/interface/args.h"
#include "genesis/memory.h"

/* ----| Internals  |----- */

static t_args_parser	*build_demo_cli(void)
{
	t_args_parser	*root;
	t_args_parser	*build;
	t_args_option	*option;

	root = args_parser_new();
	if (!root)
		return (NULL);
	args_parser_add_option(root, "verbose", 'v', "verbose output", 0);
	option = args_parser_add_option(root, "output", 'o', "output file", 0);
	args_option_add_param(option, "file", "path", args_param_specs_require,
		param_type_file);
	option = args_parser_add_option(root, "tag", 't', "tags", 0);
	args_option_add_param(option, "name", "tag name",
		args_param_specs_require | args_param_specs_nargs, param_type_str);
	args_parser_add_option(root, "global", 'g', "inherited flag",
		args_opt_spec_hinerit);
	args_parser_add_param(root, "input", "input file",
		args_param_specs_require, param_type_file);
	args_parser_add_param(root, "rest", "extra files",
		args_param_specs_nargs, param_type_file);
	build = args_parser_add_sub(root, "build", "build a target");
	option = args_parser_add_option(build, "jobs", 'j', "parallel jobs", 0);
	args_option_add_param(option, "n", "job count",
		args_param_specs_require, param_type_int);
	args_parser_add_param(build, "target", "target name",
		args_param_specs_require, param_type_str);
	return (root);
}

/** @brief Print values returned by an args_*_get_param call, then free. */
static void	print_values(
	const char	*key,
	void		*values,
	size_t		count
)
{
	size_t	i;

	ctl_array(key);
	if (values && count == 1)
		ctl_str(NULL, values);
	else if (values)
		for (i = 0; i < count; i++)
			ctl_str(NULL, ((char **)values)[i]);
	ctl_array_end();
	mem_free(values);
}

/** @brief Print an args_*_get_params array (null when NULL), then free. */
static void	print_array(
	const char	*key,
	char		**values
)
{
	size_t	i;

	if (!values)
	{
		ctl_null(key);
		return ;
	}
	ctl_array(key);
	for (i = 0; values[i]; i++)
		ctl_str(NULL, values[i]);
	ctl_array_end();
	mem_free(values);
}

static void	print_root(
	const t_args_output	*out
)
{
	t_args_output_option	*option;
	size_t					count;
	void					*values;

	ctl_object("options");
	ctl_bool("verbose", args_has_option(out, "verbose"));
	ctl_bool("global", args_has_option(out, "global"));
	ctl_bool("output", args_has_option(out, "output"));
	ctl_bool("tag", args_has_option(out, "tag"));
	ctl_object_end();
	option = args_parser_get_option(out, "output");
	count = 0;
	values = option ? args_output_option_get_param(option, "file", &count)
		: NULL;
	print_values("output_file", values, count);
	option = args_parser_get_option(out, "tag");
	count = 0;
	values = option ? args_output_option_get_param(option, "name", &count)
		: NULL;
	print_values("tag_names", values, count);
	count = 0;
	values = args_parser_get_param(out, "input", &count);
	print_values("input", values, count);
	count = 0;
	values = args_parser_get_param(out, "rest", &count);
	print_values("rest", values, count);
	option = args_parser_get_option(out, "tag");
	print_array("tag_names_array",
		option ? args_output_option_get_params(option, "name", NULL) : NULL);
	print_array("input_array", args_parser_get_params(out, "input", NULL));
	count = 7;
	print_array("rest_array", args_parser_get_params(out, "rest", &count));
	ctl_uint("rest_count", count);
}

static void	print_build(
	const t_args_output	*out
)
{
	t_args_output_parser	*sub;
	t_args_output_option	*option;
	size_t					count;
	void					*values;

	sub = args_get_sub_output(out);
	ctl_bool("sub_output", sub != NULL);
	if (!sub)
		return ;
	ctl_object("build");
	ctl_bool("jobs", args_output_parser_get_option(sub, "jobs") != NULL);
	ctl_bool("global",
		args_output_parser_get_option(sub, "global") != NULL);
	option = args_output_parser_get_option(sub, "jobs");
	count = 0;
	values = option ? args_output_option_get_param(option, "n", &count)
		: NULL;
	print_values("jobs_n", values, count);
	count = 0;
	values = args_output_parser_get_param(sub, "target", &count);
	print_values("target", values, count);
	print_array("target_array",
		args_output_parser_get_params(sub, "target", NULL));
	ctl_object_end();
}

/**
 * @brief Parse argv against the fixed CLI and print the output.
 * @details argv: the command-line arguments after the program name.
 */
static int	parse_and_print(
	int		argc,
	char	**argv
)
{
	t_args_parser	*cli;
	t_args_output	*out;
	const char		**full;
	const char		*sub;
	int				i;

	cli = build_demo_cli();
	full = malloc(sizeof(*full) * (size_t)(argc + 2));
	if (!cli || !full)
		return (2);
	full[0] = "demo";
	for (i = 0; i < argc; i++)
		full[i + 1] = argv[i];
	full[argc + 1] = NULL;
	out = args_parse(cli, argc + 1, full);
	ctl_begin();
	ctl_bool("output_null", out == NULL);
	if (out)
	{
		ctl_int("error", args_error(out));
		ctl_str("error_str", args_error_str(args_error(out)));
		sub = args_active_subcommand(out);
		ctl_str("subcommand", sub);
		print_root(out);
		if (sub)
			print_build(out);
	}
	ctl_end();
	args_output_free(out);
	args_parser_free(cli);
	free(full);
	return (0);
}

static int	scenario_parse(
	int		argc,
	char	**argv
)
{
	return (parse_and_print(argc, argv));
}

/**
 * @brief Like parse, with args_set_exit_on_help(1): the builtin help ends
 * the process before any JSON is printed.
 */
static int	scenario_parse_exit_on_help(
	int		argc,
	char	**argv
)
{
	args_set_exit_on_help(1);
	return (parse_and_print(argc, argv));
}

/**
 * @brief args_show_help(cli, argv[0]), then parse argv[1..] (the builtin
 * help must still follow args_set_exit_on_help, untouched by show_help).
 */
static int	scenario_show_help(
	int		argc,
	char	**argv
)
{
	t_args_parser	*cli;

	if (argc < 1)
		return (2);
	cli = build_demo_cli();
	if (!cli)
		return (2);
	args_show_help(cli, atoi(argv[0]));
	args_parser_free(cli);
	return (parse_and_print(argc - 1, argv + 1));
}

/** @brief argv[0]: error code (decimal) to describe. */
static int	scenario_error_str(
	int		argc,
	char	**argv
)
{
	if (argc != 1)
		return (2);
	ctl_begin();
	ctl_str("message", args_error_str((int)strtol(argv[0], NULL, 10)));
	ctl_end();
	return (0);
}

/** @brief Print the numeric value of each public error code. */
static int	scenario_error_codes(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_int("none", args_error_none);
	ctl_int("internal", args_error_internal);
	ctl_int("unknown_option", args_error_unknown_option);
	ctl_int("ambiguous_option", args_error_ambiguous_option);
	ctl_int("unknown_command", args_error_unknown_command);
	ctl_int("missing_param", args_error_missing_param);
	ctl_int("extra_param", args_error_extra_param);
	ctl_int("missing_value", args_error_missing_value);
	ctl_int("duplicate", args_error_duplicate);
	ctl_end();
	return (0);
}

/** @brief NULL definitions and outputs are rejected without crashing. */
static int	scenario_null_arguments(
	int		argc,
	char	**argv
)
{
	const char	*argv_demo[] = {"demo", NULL};
	size_t		count;

	(void)argc;
	(void)argv;
	count = 42;
	ctl_begin();
	ctl_bool("add_option_null_parser",
		args_parser_add_option(NULL, "x", 'x', NULL, 0) == NULL);
	ctl_bool("add_sub_null_parent",
		args_parser_add_sub(NULL, "x", NULL) == NULL);
	ctl_bool("add_param_null_parser",
		args_parser_add_param(NULL, "x", NULL, 0, param_type_str) == NULL);
	ctl_bool("option_add_param_null",
		args_option_add_param(NULL, "x", NULL, 0, param_type_str) == NULL);
	ctl_bool("parse_null_parser", args_parse(NULL, 1, argv_demo) == NULL);
	ctl_int("error_invalid_arg", error_invalid_arg);
	ctl_int("has_option_null", args_has_option(NULL, "x"));
	ctl_int("has_param_null", args_has_param(NULL, "x"));
	ctl_int("has_sub_null", args_has_sub(NULL, "x"));
	ctl_bool("get_param_null",
		args_parser_get_param(NULL, "x", &count) == NULL);
	ctl_bool("get_option_null", args_parser_get_option(NULL, "x") == NULL);
	ctl_bool("active_subcommand_null", args_active_subcommand(NULL) == NULL);
	ctl_bool("sub_output_null", args_get_sub_output(NULL) == NULL);
	args_parser_free(NULL);
	args_output_free(NULL);
	ctl_bool("free_null_returned", 1);
	ctl_end();
	return (0);
}

/** @brief The root parser exists and carries the built-in help option. */
static int	scenario_new_parser(
	int		argc,
	char	**argv
)
{
	t_args_parser	*cli;

	(void)argc;
	(void)argv;
	cli = args_parser_new();
	ctl_begin();
	ctl_bool("created", cli != NULL);
	ctl_end();
	args_parser_free(cli);
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"parse", scenario_parse},
	{"parse_exit_on_help", scenario_parse_exit_on_help},
	{"show_help", scenario_show_help},
	{"error_str", scenario_error_str},
	{"error_codes", scenario_error_codes},
	{"null_arguments", scenario_null_arguments},
	{"new_parser", scenario_new_parser},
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
