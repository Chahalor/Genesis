/**
 * @file memory_arena.c
 * @brief Control program for the lib/memory arenas.
 * @details Each scenario prints the observed results;
 * tests/cases/memory_arena holds the expected values. Built against both
 * memory managers (tree and bucket): every observation is mode-independent.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/memory.h"
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

static size_t	g_allocations;
static size_t	g_releases;
static size_t	g_fail_at;
static size_t	g_failures;

static void	*counted_alloc(
	size_t	size
)
{
	g_allocations++;
	if (g_allocations == g_fail_at)
	{
		g_failures++;
		return (NULL);
	}
	return (malloc(size));
}

static void	counted_free(
	void	*ptr
)
{
	g_releases++;
	free(ptr);
}

static int	scenario_capacity_reset_and_trim(
	int		argc,
	char	**argv
)
{
	MEM_ARENA		*arena;
	unsigned char	*bytes;
	unsigned char	*last;

	(void)argc;
	(void)argv;
	ctl_begin();
	arena = mem_arena_new();
	ctl_bool("new_ok", arena != NULL);
	bytes = mem_arena_alloc(arena, 64u * 1024u);
	ctl_bool("alloc_full_ok", bytes != NULL);
	if (bytes)
	{
		ctl_int("first_byte", bytes[0]);
		ctl_int("last_byte", bytes[64u * 1024u - 1]);
	}

	errno = 0;
	ctl_bool("alloc_exhausted_null", mem_arena_alloc(arena, 1) == NULL);
	ctl_status("alloc_exhausted_errno", errno);
	mem_arena_reset(arena);
	mem_arena_trim(arena);
	ctl_bool("alloc_after_trim_ok", mem_arena_alloc(arena, 32) != NULL);
	last = mem_arena_alloc(arena, 1);
	ctl_uint("next_alignment_remainder",
		(uintptr_t)last % _Alignof(max_align_t));
	mem_arena_free(arena);
	ctl_end();
	return (0);
}

static int	scenario_rewind_preserves_before_mark(
	int		argc,
	char	**argv
)
{
	MEM_ARENA		*arena;
	MEM_ARENA		*other;
	unsigned char	*before;
	unsigned char	*after;
	unsigned char	*again;
	t_arena_mark	first;
	t_arena_mark	later;
	t_arena_mark	replacement;

	(void)argc;
	(void)argv;
	ctl_begin();
	arena = mem_arena_new();
	ctl_bool("new_ok", arena != NULL);
	other = mem_arena_new();
	ctl_bool("other_ok", other != NULL);
	before = mem_arena_alloc(arena, 32);
	ctl_bool("before_ok", before != NULL);
	if (!arena || !other || !before)
	{
		ctl_end();
		return (0);
	}

	memset(before, 0x5a, 32);
	first = mem_arena_mark(arena);
	ctl_bool("first_mark_ok", first != NULL);
	after = mem_arena_alloc(arena, 32);
	ctl_bool("after_ok", after != NULL);
	if (!after)
	{
		ctl_end();
		return (0);
	}

	memset(after, 0xa5, 32);
	later = mem_arena_mark(arena);
	ctl_bool("later_mark_ok", later != NULL);
	ctl_bool("third_alloc_ok", mem_arena_alloc(arena, 32) != NULL);
	errno = 0;
	mem_arena_rewind(other, first);
	ctl_status("rewind_foreign_errno", errno);
	ctl_int("after_kept_byte", after[0]);
	mem_arena_rewind(arena, first);
	ctl_int("before_first_byte", before[0]);
	ctl_int("before_last_byte", before[31]);
	again = mem_arena_alloc(arena, 32);
	ctl_bool("again_reuses_after", again == after);
	ctl_int("again_first_byte", again ? again[0] : -1);
	errno = 0;
	mem_arena_rewind(arena, later);
	ctl_status("rewind_discarded_errno", errno);
	replacement = mem_arena_mark(arena);
	ctl_bool("replacement_ok", replacement != NULL);
	ctl_bool("replacement_differs", replacement != later);
	errno = 0;
	mem_arena_rewind(arena, later);
	ctl_status("rewind_stale_errno", errno);
	mem_arena_rewind(arena, first);
	ctl_int("before_after_second_rewind", before[0]);
	mem_arena_free(other);
	mem_arena_free(arena);
	ctl_end();
	return (0);
}

static int	scenario_dup_and_invalid_arguments(
	int		argc,
	char	**argv
)
{
	MEM_ARENA	*arena;
	char		*tracked;
	char		*copy;
	char		text[] = "abc";

	(void)argc;
	(void)argv;
	ctl_begin();
	arena = mem_arena_new();
	ctl_bool("new_ok", arena != NULL);
	copy = mem_arena_dup(arena, text, 4);
	ctl_str("dup_sized", copy);
	tracked = mem_dup(text, 4);
	ctl_bool("tracked_ok", tracked != NULL);
	copy = mem_arena_dup(arena, tracked, -1);
	ctl_str("dup_tracked", copy);
	mem_free(tracked);
	errno = 0;
	ctl_bool("dup_untracked_null", mem_arena_dup(arena, text, -1) == NULL);
	ctl_status("dup_untracked_errno", errno);
	errno = 0;
	ctl_bool("alloc_zero_null", mem_arena_alloc(arena, 0) == NULL);
	ctl_status("alloc_zero_errno", errno);
	errno = 0;
	ctl_bool("dup_null_source_null", mem_arena_dup(arena, NULL, 4) == NULL);
	ctl_status("dup_null_source_errno", errno);
	mem_arena_free(arena);
	mem_free_all();
	ctl_end();
	return (0);
}

static int	scenario_uses_current_global_allocator(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	saved = G_SETTINGS;
	MEM_ARENA					*arena;

	(void)argc;
	(void)argv;
	ctl_begin();
	mem_free_all();
	arena = mem_arena_new();
	ctl_bool("new_ok", arena != NULL);
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	ctl_bool("mark_ok", mem_arena_mark(arena) != NULL);
	mem_arena_reset(arena);
	mem_arena_trim(arena);
	ctl_bool("alloc_ok", mem_arena_alloc(arena, 8) != NULL);
	mem_free_all();
	ctl_bool("at_least_two_allocations", g_allocations >= 2);
	ctl_bool("releases_cover_allocations", g_releases >= g_allocations);
	G_SETTINGS = saved;
	ctl_end();
	return (0);
}

static int	scenario_allocation_failures(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	saved = G_SETTINGS;
	MEM_ARENA					*arena;

	(void)argc;
	(void)argv;
	ctl_begin();
	mem_free_all();
	G_SETTINGS.allocator.alloc = counted_alloc;
	G_SETTINGS.allocator.free = counted_free;
	g_fail_at = 1;
	errno = 0;
	ctl_bool("new_first_failure_null", mem_arena_new() == NULL);
	ctl_status("new_first_failure_errno", errno);
	g_fail_at = 3;
	errno = 0;
	ctl_bool("new_third_failure_null", mem_arena_new() == NULL);
	ctl_status("new_third_failure_errno", errno);
	ctl_bool("new_failures_balanced",
		g_allocations - g_failures == g_releases);
	g_fail_at = 0;
	arena = mem_arena_new();
	ctl_bool("new_ok", arena != NULL);
	g_fail_at = g_allocations + 1;
	errno = 0;
	ctl_bool("mark_failure_null", mem_arena_mark(arena) == NULL);
	ctl_status("mark_failure_errno", errno);
	mem_arena_reset(arena);
	mem_arena_trim(arena);
	g_fail_at = g_allocations + 1;
	errno = 0;
	ctl_bool("alloc_failure_null", mem_arena_alloc(arena, 8) == NULL);
	ctl_status("alloc_failure_errno", errno);
	mem_arena_free(arena);
	ctl_bool("final_balanced", g_allocations - g_failures == g_releases);
	G_SETTINGS = saved;
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"capacity_reset_and_trim", scenario_capacity_reset_and_trim},
	{"rewind_preserves_before_mark", scenario_rewind_preserves_before_mark},
	{"dup_and_invalid_arguments", scenario_dup_and_invalid_arguments},
	{"uses_current_global_allocator",
		scenario_uses_current_global_allocator},
	{"allocation_failures", scenario_allocation_failures},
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
