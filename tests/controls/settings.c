/**
 * @file settings.c
 * @brief Control program for core/setting (global allocator callbacks).
 */

/* ----| Headers    |----- */
	/* Standard */
#include <stdlib.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

static size_t	g_calls;

static void	*custom_alloc(
	size_t	size
)
{
	g_calls++;
	return (malloc(size));
}

static void	custom_free(
	void	*ptr
)
{
	g_calls++;
	free(ptr);
}

static void	*custom_realloc(
	void	*ptr,
	size_t	size
)
{
	g_calls++;
	return (realloc(ptr, size));
}

static int	scenario_global_allocator_callbacks(
	int		argc,
	char	**argv
)
{
	void	*ptr;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_object("defaults");
	ctl_bool("alloc_is_malloc", G_SETTINGS.allocator.alloc == malloc);
	ctl_bool("free_is_free", G_SETTINGS.allocator.free == free);
	ctl_bool("realloc_is_realloc", G_SETTINGS.allocator.realloc == realloc);
	ctl_object_end();
	G_SETTINGS.allocator.alloc = custom_alloc;
	G_SETTINGS.allocator.free = custom_free;
	G_SETTINGS.allocator.realloc = custom_realloc;
	ptr = G_SETTINGS.allocator.alloc(8);
	ctl_bool("alloc_ok", ptr != NULL);
	ptr = G_SETTINGS.allocator.realloc(ptr, 16);
	ctl_bool("realloc_ok", ptr != NULL);
	G_SETTINGS.allocator.free(ptr);
	ctl_uint("custom_calls", g_calls);
	G_SETTINGS.allocator.alloc = malloc;
	G_SETTINGS.allocator.free = free;
	G_SETTINGS.allocator.realloc = realloc;
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"global_allocator_callbacks", scenario_global_allocator_callbacks},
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
