/**
 * @file map.c
 * @brief Control program for types/map (hash map with string keys).
 * @details The `ops` scenario runs one operation per argument on a single
 * map and prints one result per operation, in order:
 * @code
 * setup:N      status of hash_map_setup(N)
 * add:K=V      status of hash_map_add(K, V)      (V borrowed from argv)
 * find:K       value found, or null
 * ptr:K=V      whether hash_map_find_ptr found K; when it did, V is stored
 *              through the slot
 * contains:K   bool
 * replace:K=V  status of hash_map_replace
 * remove:K     null (hash_map_remove returns nothing)
 * resize:N     status of hash_map_resize(N), N may be -1
 * many:N       status of adding keys k0..k<N-1>, then finding each: OK, the
 *              first failing add status, or "lost" when a key is not found
 * len / cap    length / capacity
 * destroy      status of hash_map_destroy
 * @endcode
 * The map is destroyed at exit, so Valgrind sees any leaked entry.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/types/map.h"

/* ----| Internals  |----- */

/** @brief Split "K=V" in place; V is "" when there is no '='. */
static char	*split_value(
	char	*arg
)
{
	char	*eq;

	eq = strchr(arg, '=');
	if (!eq)
		return (arg + strlen(arg));
	*eq = '\0';
	return (eq + 1);
}

static void	op_many(
	t_hash_map	*map,
	long		n
)
{
	static char	keys[4096][8];
	long		i;
	int			status;

	if (n < 0 || n > 4096)
	{
		ctl_str(NULL, "bad count");
		return ;
	}
	for (i = 0; i < n; i++)
	{
		snprintf(keys[i], sizeof(keys[i]), "k%ld", i);
		status = hash_map_add(map, keys[i], keys[i]);
		if (status)
		{
			ctl_status(NULL, status);
			return ;
		}
	}
	for (i = 0; i < n; i++)
	{
		if (hash_map_find(map, keys[i]) != keys[i])
		{
			ctl_str(NULL, "lost");
			return ;
		}
	}
	ctl_status(NULL, 0);
}

static void	run_op(
	t_hash_map	*map,
	char		*op
)
{
	char	*arg;
	char	*value;
	void	**slot;

	arg = strchr(op, ':');
	if (arg)
		*arg++ = '\0';
	value = arg ? split_value(arg) : NULL;
	if (!strcmp(op, "setup"))
		ctl_status(NULL, hash_map_setup(map, strtoul(arg, NULL, 10)));
	else if (!strcmp(op, "add"))
		ctl_status(NULL, hash_map_add(map, arg, value));
	else if (!strcmp(op, "find"))
		ctl_str(NULL, hash_map_find(map, arg));
	else if (!strcmp(op, "ptr"))
	{
		slot = hash_map_find_ptr(map, arg);
		if (slot)
			*slot = value;
		ctl_bool(NULL, slot != NULL);
	}
	else if (!strcmp(op, "contains"))
		ctl_bool(NULL, hash_map_contains(map, arg));
	else if (!strcmp(op, "replace"))
		ctl_status(NULL, hash_map_replace(map, arg, value));
	else if (!strcmp(op, "remove"))
	{
		hash_map_remove(map, arg);
		ctl_null(NULL);
	}
	else if (!strcmp(op, "resize"))
		ctl_status(NULL, hash_map_resize(map, strtol(arg, NULL, 10)));
	else if (!strcmp(op, "many"))
		op_many(map, strtol(arg, NULL, 10));
	else if (!strcmp(op, "len"))
		ctl_uint(NULL, map->length);
	else if (!strcmp(op, "cap"))
		ctl_uint(NULL, map->capacity);
	else if (!strcmp(op, "destroy"))
		ctl_status(NULL, hash_map_destroy(map));
	else
		ctl_str(NULL, "unknown op");
}

static int	scenario_ops(
	int		argc,
	char	**argv
)
{
	t_hash_map	map = {0};
	int			i;

	ctl_begin();
	ctl_array("results");
	for (i = 0; i < argc; i++)
		run_op(&map, argv[i]);
	ctl_array_end();
	ctl_end();
	hash_map_destroy(&map);
	return (0);
}

/** @brief Every function with NULL arguments or a map not set up. */
static int	scenario_null_arguments(
	int		argc,
	char	**argv
)
{
	t_hash_map	map = {0};
	t_hash_map	active = {0};

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("setup_null", hash_map_setup(NULL, 4));
	ctl_status("setup_zero", hash_map_setup(&map, 0));
	ctl_status("add_not_set_up", hash_map_add(&map, "a", NULL));
	ctl_status("destroy_null", hash_map_destroy(NULL));
	ctl_status("destroy_empty", hash_map_destroy(&map));
	hash_map_setup(&active, 4);
	ctl_status("add_null_map", hash_map_add(NULL, "a", NULL));
	ctl_status("add_null_key", hash_map_add(&active, NULL, NULL));
	ctl_bool("find_null_key", hash_map_find(&active, NULL) == NULL);
	ctl_bool("find_not_set_up", hash_map_find(&map, "a") == NULL);
	ctl_bool("find_ptr_null", hash_map_find_ptr(NULL, "a") == NULL);
	ctl_bool("contains_null", hash_map_contains(NULL, "a"));
	ctl_status("replace_null", hash_map_replace(&active, NULL, NULL));
	ctl_status("resize_zero", hash_map_resize(&active, 0));
	ctl_status("resize_not_set_up", hash_map_resize(&map, 8));
	hash_map_remove(NULL, "a");
	hash_map_remove(&active, NULL);
	hash_map_remove(&map, "a");
	ctl_bool("remove_null_survives", 1);
	ctl_end();
	hash_map_destroy(&active);
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"ops", scenario_ops},
	{"null_arguments", scenario_null_arguments},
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
