/**
 * @file buffer.c
 * @brief Control program for core/buffer and its error descriptor.
 * @details Each scenario prints the observed results; tests/cases/buffer
 * holds the expected values.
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
#include "genesis/core/buffer/buffer.h"
#include "genesis/core/buffer/error.h"
#include "genesis/core/setting/setting.h"

/* ----| Internals  |----- */

static size_t	g_allocation_calls;
static size_t	g_release_calls;

static void	*failed_alloc(
	size_t	size
)
{
	(void)size;
	return (NULL);
}

static void	*failed_realloc(
	void	*ptr,
	size_t	size
)
{
	(void)ptr;
	(void)size;
	return (NULL);
}

static void	*fail_second_alloc(
	size_t	size
)
{
	g_allocation_calls++;
	if (g_allocation_calls == 2)
		return (NULL);
	return (malloc(size));
}

static void	count_free(
	void	*ptr
)
{
	g_release_calls++;
	free(ptr);
}

/** @brief realloc that always returns a new block, copying 2 bytes. */
static void	*moving_realloc(
	void	*ptr,
	size_t	size
)
{
	void	*replacement = malloc(size);

	if (!replacement)
		return (NULL);
	if (ptr)
	{
		memcpy(replacement, ptr, 2);
		free(ptr);
	}
	return (replacement);
}

static void	print_state(
	const char					*key,
	const t_genesis_core_buffer	*buffer
)
{
	ctl_object(key);
	ctl_bool("bytes_null", buffer->bytes == NULL);
	ctl_uint("length", buffer->length);
	ctl_uint("capacity", buffer->capacity);
	ctl_mem("content", buffer->bytes, buffer->length);
	ctl_object_end();
}

static int	scenario_init_zero_and_release(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};
	t_genesis_core_buffer	*owned;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("init_null", core_buffer_init(NULL, 2));
	ctl_status("init_zero", core_buffer_init(&buffer, 0));
	print_state("after_init", &buffer);
	ctl_status("append", core_buffer_append(&buffer, "ab", 2));
	print_state("after_append", &buffer);
	core_buffer_deinit(&buffer);
	print_state("after_deinit", &buffer);
	owned = core_buffer_new(0);
	ctl_bool("new_zero_allocated", owned != NULL);
	ctl_bool("new_zero_bytes_null", owned && owned->bytes == NULL);
	core_buffer_free(owned);
	ctl_end();
	return (0);
}

static int	scenario_growth_and_self_append(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("init", core_buffer_init(&buffer, 2));
	ctl_status("append", core_buffer_append(&buffer, "ab", 2));
	ctl_status("self_append",
		core_buffer_append(&buffer, buffer.bytes, 2));
	ctl_mem("content", buffer.bytes, buffer.length);
	ctl_status("resize", core_buffer_resize(&buffer, 6));
	ctl_uint("resized_length", buffer.length);
	ctl_int("byte_4", buffer.bytes[4]);
	ctl_int("byte_5", buffer.bytes[5]);
	core_buffer_clear(&buffer);
	ctl_uint("cleared_length", buffer.length);
	core_buffer_deinit(&buffer);
	ctl_end();
	return (0);
}

static int	scenario_self_append_after_move(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};
	void					*(*old_realloc)(void *, size_t);

	(void)argc;
	(void)argv;
	old_realloc = G_SETTINGS.allocator.realloc;
	ctl_begin();
	ctl_status("init", core_buffer_init(&buffer, 2));
	ctl_status("append", core_buffer_append(&buffer, "ab", 2));
	G_SETTINGS.allocator.realloc = moving_realloc;
	ctl_status("self_append",
		core_buffer_append(&buffer, buffer.bytes, 2));
	G_SETTINGS.allocator.realloc = old_realloc;
	ctl_mem("content", buffer.bytes, buffer.length);
	core_buffer_deinit(&buffer);
	ctl_end();
	return (0);
}

static int	scenario_fixed_append_and_invalid_state(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};
	t_genesis_core_buffer	invalid = {.bytes = NULL, .length = 2,
		.capacity = 1};

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("reserve_null", core_buffer_reserve(NULL, 2));
	ctl_status("resize_null", core_buffer_resize(NULL, 2));
	ctl_status("append_null", core_buffer_append(NULL, "a", 1));
	ctl_status("append_fixed_null", core_buffer_append_fixed(NULL, "a", 1));
	ctl_status("append_invalid_state",
		core_buffer_append(&invalid, "a", 1));
	core_buffer_deinit(NULL);
	core_buffer_free(NULL);
	core_buffer_clear(NULL);
	ctl_status("init", core_buffer_init(&buffer, 3));
	ctl_status("fixed_fits", core_buffer_append_fixed(&buffer, "ab", 2));
	ctl_status("fixed_overflows",
		core_buffer_append_fixed(&buffer, "cd", 2));
	ctl_status("fixed_self",
		core_buffer_append_fixed(&buffer, buffer.bytes, 1));
	print_state("final", &buffer);
	core_buffer_deinit(&buffer);
	ctl_end();
	return (0);
}

static int	scenario_invalid_source_and_overflow(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("init", core_buffer_init(&buffer, 8));
	ctl_status("append", core_buffer_append(&buffer, "abc", 3));
	ctl_status("source_past_length",
		core_buffer_append(&buffer, buffer.bytes + 4, 1));
	ctl_status("source_null", core_buffer_append(&buffer, NULL, 1));
	ctl_status("length_overflow",
		core_buffer_append(&buffer, "x", SIZE_MAX));
	ctl_status("fixed_too_long",
		core_buffer_append_fixed(&buffer, "123456", 6));
	ctl_uint("length", buffer.length);
	core_buffer_deinit(&buffer);
	ctl_end();
	return (0);
}

static int	scenario_allocation_failure_is_atomic(
	int		argc,
	char	**argv
)
{
	t_genesis_core_buffer	buffer = {0};
	void					*(*old_alloc)(size_t);
	void					*(*old_realloc)(void *, size_t);

	(void)argc;
	(void)argv;
	old_alloc = G_SETTINGS.allocator.alloc;
	old_realloc = G_SETTINGS.allocator.realloc;
	ctl_begin();
	G_SETTINGS.allocator.alloc = failed_alloc;
	ctl_status("init_alloc_fails", core_buffer_init(&buffer, 4));
	ctl_bool("bytes_null", buffer.bytes == NULL);
	ctl_bool("new_alloc_fails_null", core_buffer_new(4) == NULL);
	G_SETTINGS.allocator.alloc = old_alloc;
	ctl_status("init", core_buffer_init(&buffer, 4));
	G_SETTINGS.allocator.realloc = failed_realloc;
	ctl_status("reserve_realloc_fails", core_buffer_reserve(&buffer, 16));
	G_SETTINGS.allocator.realloc = old_realloc;
	ctl_uint("capacity_kept", buffer.capacity);
	ctl_bool("bytes_kept", buffer.bytes != NULL);
	core_buffer_deinit(&buffer);
	ctl_end();
	return (0);
}

static int	scenario_new_second_allocation_failure(
	int		argc,
	char	**argv
)
{
	void	*(*old_alloc)(size_t);
	void	(*old_free)(void *);
	void	*result;

	(void)argc;
	(void)argv;
	old_alloc = G_SETTINGS.allocator.alloc;
	old_free = G_SETTINGS.allocator.free;
	g_allocation_calls = 0;
	g_release_calls = 0;
	G_SETTINGS.allocator.alloc = fail_second_alloc;
	G_SETTINGS.allocator.free = count_free;
	errno = 0;
	result = core_buffer_new(4);
	ctl_begin();
	ctl_bool("result_null", result == NULL);
	ctl_status("errno", errno);
	ctl_uint("allocation_calls", g_allocation_calls);
	ctl_uint("release_calls", g_release_calls);
	ctl_end();
	G_SETTINGS.allocator.alloc = old_alloc;
	G_SETTINGS.allocator.free = old_free;
	return (0);
}

/** @brief argv[0]: status code to describe (decimal). */
static int	scenario_strerror(
	int		argc,
	char	**argv
)
{
	int	code;

	if (argc != 1)
		return (2);
	code = atoi(argv[0]);
	ctl_begin();
	ctl_str("message", core_buffer_strerror(code));
	ctl_str("libc_message", code > 0 ? strerror(code) : NULL);
	ctl_end();
	return (0);
}

static int	scenario_descriptor(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_str("name", genesis_buffer_error_module.name);
	ctl_bool("describe_is_strerror",
		genesis_buffer_error_module.describe == core_buffer_strerror);
	ctl_int("source_out_of_range_code", -BUFFER_ERROR_SOURCE_OUT_OF_RANGE);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"init_zero_and_release", scenario_init_zero_and_release},
	{"growth_and_self_append", scenario_growth_and_self_append},
	{"self_append_after_move", scenario_self_append_after_move},
	{"fixed_append_and_invalid_state",
		scenario_fixed_append_and_invalid_state},
	{"invalid_source_and_overflow", scenario_invalid_source_and_overflow},
	{"allocation_failure_is_atomic", scenario_allocation_failure_is_atomic},
	{"new_second_allocation_failure",
		scenario_new_second_allocation_failure},
	{"strerror", scenario_strerror},
	{"descriptor", scenario_descriptor},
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
