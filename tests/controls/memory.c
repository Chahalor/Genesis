/**
 * @file memory.c
 * @brief Control program for lib/memory (tracked allocations).
 * @details Each scenario prints the observed results; tests/cases/memory
 * holds the expected values. Built against both memory managers (tree and
 * bucket): every observation is mode-independent.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/memory.h"
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

static size_t	g_alloc_calls;
static size_t	g_release_calls;

static void	*counted_alloc(
	size_t	size
)
{
	g_alloc_calls++;
	return (malloc(size));
}

static void	counted_free(
	void	*ptr
)
{
	g_release_calls++;
	free(ptr);
}

static int	scenario_free_unregisters_and_rejects_unknown(
	int		argc,
	char	**argv
)
{
	char	*bytes;
	char	foreign = 'x';

	(void)argc;
	(void)argv;
	ctl_begin();
	bytes = mem_alloc(4);
	ctl_bool("alloc_ok", bytes != NULL);
	if (bytes)
		memcpy(bytes, "abc", 4);
	mem_free(bytes);
	errno = 0;
	ctl_bool("realloc_freed_null", mem_realloc(bytes, 8) == NULL);
	ctl_status("realloc_freed_errno", errno);
	errno = 0;
	mem_free(&foreign);
	ctl_status("free_foreign_errno", errno);
	mem_free(NULL);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_realloc_preserves_data(
	int		argc,
	char	**argv
)
{
	char	*bytes;
	char	*grown;

	(void)argc;
	(void)argv;
	ctl_begin();
	bytes = mem_alloc(4);
	ctl_bool("alloc_ok", bytes != NULL);
	if (bytes)
		memcpy(bytes, "abc", 4);
	grown = mem_realloc(bytes, 16);
	ctl_bool("realloc_ok", grown != NULL);
	ctl_mem("content", grown, 4);
	mem_free(grown);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_realloc_failure_keeps_old_block(
	int		argc,
	char	**argv
)
{
	char	*bytes;

	(void)argc;
	(void)argv;
	ctl_begin();
	bytes = mem_alloc(4);
	ctl_bool("alloc_ok", bytes != NULL);
	if (bytes)
		memcpy(bytes, "abc", 4);
	errno = 0;
	ctl_bool("realloc_null", mem_realloc(bytes, SIZE_MAX) == NULL);
	ctl_status("realloc_errno", errno);
	ctl_mem("content", bytes, 4);
	mem_free(bytes);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_dup_and_boundaries(
	int		argc,
	char	**argv
)
{
	char	*bytes;
	char	*copy;
	char	foreign[] = "xy";

	(void)argc;
	(void)argv;
	ctl_begin();
	bytes = mem_dup("ab", 2);
	ctl_bool("dup_ok", bytes != NULL);
	copy = mem_dup(bytes, -1);
	ctl_bool("dup_tracked_ok", copy != NULL);
	ctl_mem("dup_tracked_content", copy, 2);
	errno = 0;
	ctl_bool("dup_too_long_null", mem_dup(bytes, 3) == NULL);
	ctl_status("dup_too_long_errno", errno);
	errno = 0;
	ctl_bool("dup_zero_null", mem_dup(bytes, 0) == NULL);
	ctl_status("dup_zero_errno", errno);
	mem_free(copy);
	mem_free(bytes);
	errno = 0;
	ctl_bool("dup_foreign_null", mem_dup(foreign, -1) == NULL);
	ctl_status("dup_foreign_errno", errno);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_zero_and_reset(
	int		argc,
	char	**argv
)
{
	char	*bytes;

	(void)argc;
	(void)argv;
	ctl_begin();
	errno = 0;
	ctl_bool("alloc_zero_null", mem_alloc(0) == NULL);
	ctl_status("alloc_zero_errno", errno);
	errno = 0;
	ctl_bool("realloc_null_zero_null", mem_realloc(NULL, 0) == NULL);
	ctl_status("realloc_null_zero_errno", errno);
	bytes = mem_realloc(NULL, 4);
	ctl_bool("realloc_null_ok", bytes != NULL);
	mem_free(bytes);
	bytes = mem_alloc(4);
	ctl_bool("alloc_ok", bytes != NULL);
	errno = EIO;
	ctl_bool("realloc_to_zero_null", mem_realloc(bytes, 0) == NULL);
	ctl_status("realloc_to_zero_errno", errno);
	errno = 0;
	ctl_bool("realloc_released_null", mem_realloc(bytes, 4) == NULL);
	ctl_status("realloc_released_errno", errno);
	bytes = mem_alloc(4);
	ctl_bool("alloc_before_reset_ok", bytes != NULL);
	mem_free_all();
	mem_free_all();
	bytes = mem_alloc(4);
	ctl_bool("alloc_after_reset_ok", bytes != NULL);
	mem_free(bytes);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_many_deletions(
	int		argc,
	char	**argv
)
{
	void	*blocks[256];
	size_t	allocated;
	size_t	i;

	(void)argc;
	(void)argv;
	ctl_begin();
	allocated = 0;
	i = 0;
	while (i < 256)
	{
		blocks[i] = mem_alloc(i + 1);
		if (blocks[i])
			allocated++;
		i++;
	}

	ctl_uint("allocated", allocated);
	i = 0;
	while (i < 256)
	{
		mem_free(blocks[(i * 73) % 256]);
		i++;
	}

	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_global_allocator_is_read_directly(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	old_settings = G_SETTINGS;
	void						*earlier;
	void						*bytes;

	(void)argc;
	(void)argv;
	ctl_begin();
	mem_free_all();
	earlier = mem_alloc(8);
	ctl_bool("earlier_ok", earlier != NULL);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	bytes = mem_alloc(8);
	ctl_bool("alloc_ok", bytes != NULL);
	mem_free(bytes);
	ctl_bool("custom_alloc_called", g_alloc_calls > 0);
	ctl_bool("calls_match_releases", g_alloc_calls == g_release_calls);
	G_SETTINGS = old_settings;
	mem_free(earlier);
	mem_free_all();
	ctl_end();
	return (0);
}

/**
 * @brief Allocate 32 blocks, release all but argv[1] of them and return,
 * with G_SETTINGS.memory.keep_at_exit set to argv[0].
 * @details What happens to the kept blocks is observed by the leak checker
 * of the run (exit status), not by this program.
 */
static int	scenario_exit_with_blocks(
	int		argc,
	char	**argv
)
{
	void	*blocks[32];
	size_t	kept;
	size_t	i;

	if (argc != 2)
		return (2);
	G_SETTINGS.memory.keep_at_exit = atoi(argv[0]);
	kept = strtoul(argv[1], NULL, 10);
	if (kept > 32)
		return (2);
	for (i = 0; i < 32; i++)
		blocks[i] = mem_alloc(i + 1);
	for (i = kept; i < 32; i++)
		mem_free(blocks[i]);
	ctl_begin();
	ctl_uint("kept", kept);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"exit_with_blocks", scenario_exit_with_blocks},
	{"free_unregisters_and_rejects_unknown",
		scenario_free_unregisters_and_rejects_unknown},
	{"realloc_preserves_data", scenario_realloc_preserves_data},
	{"realloc_failure_keeps_old_block",
		scenario_realloc_failure_keeps_old_block},
	{"dup_and_boundaries", scenario_dup_and_boundaries},
	{"zero_and_reset", scenario_zero_and_reset},
	{"many_deletions", scenario_many_deletions},
	{"global_allocator_is_read_directly",
		scenario_global_allocator_is_read_directly},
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
