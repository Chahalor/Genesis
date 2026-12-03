/**
 * @file memory_tree.c
 * @brief Control program for the red-black tree of the lib/memory tree
 * manager (MEM_MANAGER_TYPE == 1).
 * @details Kept apart from memory.c because the tree only exists in the
 * default build: the bucket flavor does not build this program, as the old
 * suite only ran this test with MEM_MANAGER_TYPE == 1. tests/cases/memory_tree
 * holds the expected values.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdlib.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/memory.h"
#include "genesis/memory/_internal_/_memory.h"
#include "genesis/core/setting/setting.h"

#if GENESIS_MEM_MANAGER_TYPE != 1
# error "memory_tree requires the tree memory manager (MEM_MANAGER_TYPE == 1)"
#endif

/* ----| Internals  |----- */

static size_t	g_calls;
static size_t	g_releases;
static size_t	g_fail_at;

static void	*fail_alloc(
	size_t	size
)
{
	g_calls++;
	if (g_calls == g_fail_at)
		return (NULL);
	return (malloc(size));
}

static void	fail_free(
	void	*ptr
)
{
	g_releases++;
	free(ptr);
}

static int	scenario_tree_allocation_failures(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	saved = G_SETTINGS;
	rb_tree						*tree;

	(void)argc;
	(void)argv;
	ctl_begin();
	G_SETTINGS.allocator.alloc = fail_alloc;
	G_SETTINGS.allocator.free = fail_free;
	g_fail_at = 1;
	ctl_bool("init_first_failure_null", mem_rb_init_() == NULL);
	ctl_uint("init_first_failure_releases", g_releases);
	g_fail_at = 3;
	ctl_bool("init_third_failure_null", mem_rb_init_() == NULL);
	ctl_uint("init_third_failure_releases", g_releases);
	g_fail_at = 0;
	tree = mem_rb_init_();
	ctl_bool("init_ok", tree != NULL);
	g_fail_at = g_calls + 1;
	errno = 0;
	ctl_bool("node_failure_null", tree && mem_rb_create_node_(tree, 8) == NULL);
	ctl_status("node_failure_errno", errno);
	if (tree)
	{
		G_SETTINGS.allocator.free(tree->nil);
		G_SETTINGS.allocator.free(tree);
	}

	ctl_uint("final_releases", g_releases);
	G_SETTINGS = saved;
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"tree_allocation_failures", scenario_tree_allocation_failures},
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
