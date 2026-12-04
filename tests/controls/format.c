/**
 * @file format.c
 * @brief Control program for interface/format, its registry and builtins.
 * @details Each scenario prints the observed results; tests/cases/format
 * holds the expected values. Every scenario runs in a fresh process, so it
 * sets up the registry and the settings it needs itself.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <wchar.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/interface/format.h"
#include "genesis/core/setting/setting.h"
#include "genesis/interface/format/setting.h"
#include "genesis/interface/format/error.h"
#include "genesis/error.h"
#include "genesis/types/uuid.h"
#include "genesis/interface/format/_internal_/_format.h"
#include "genesis/standards/formating.h"

/*
 * Opaque JSON/TOML prototypes: the public files headers forward-declare
 * enums, which the pedantic control build rejects. Default TOML settings
 * allocate with mem_alloc, so mem_free releases both stringify results.
 */
typedef struct s_json	JSON;
typedef struct s_toml	TOML;

JSON	*json_load_str(
	const char *const restrict	format,
	...
);
char	*json_stringify(
	JSON		*json,
	const int	pretty
);
int		json_unload(
	JSON	*json
);
TOML	*toml_load_str(
	const char *const restrict	format,
	...
);
char	*toml_stringify(
	TOML		*toml,
	const int	pretty
);
int		toml_unload(
	TOML	*toml
);

/* ----| Internals  |----- */

typedef struct s_counting_allocator
{
	size_t	allocations;
	size_t	frees;
}	t_counting_allocator;

typedef struct s_fail_after_allocator
{
	size_t	attempts;
	size_t	successes;
	size_t	frees;
	size_t	limit;
}	t_fail_after_allocator;

static t_counting_allocator		*g_counter;
static t_fail_after_allocator	*g_fail_after;
static int						g_option_calls;

static const t_genesis_global_settings	g_libc_settings = {
	.allocator = {.alloc = malloc, .free = free, .realloc = realloc}
};

/** @brief Print a dynamic result (null when NULL) and release it. */
static void	print_result(
	const char	*key,
	char		*result
)
{
	ctl_str(key, result);
	mem_free(result);
}

/** @brief Run one format call so the builtins are registered. */
static void	prime_builtins(void)
{
	mem_free(genesis_format(""));
}

/**
 * @brief Remove the builtin tags so the registry is empty at exit, as it was
 * at the end of the former shared-process test run. Statuses are ignored.
 */
static void	release_builtins(void)
{
	genesis_format_rm(GENESIS_FORMAT_BLTN_COLOR);
	genesis_format_rm(GENESIS_FORMAT_UUID);
	genesis_format_rm(GENESIS_FORMAT_JSON);
	genesis_format_rm(GENESIS_FORMAT_TOML);
}

static void	restore_format_defaults(
	const char	*key
)
{
	genesis_format_settings.max_output = SIZE_MAX - 1;
	ctl_status(key, genesis_format_settings.apply());
}

static char	*custom(
	const void	*value,
	const char	*options
)
{
	const char	*text = value;
	char		*out;

	out = mem_alloc(strlen(text) + strlen(options) + 2);
	if (!out)
		return (NULL);
	strcpy(out, text);
	strcat(out, ":");
	strcat(out, options);
	return (out);
}

static char	*replacement(
	const void	*value,
	const char	*options
)
{
	char	*result;

	(void)value;
	(void)options;
	result = mem_alloc(4);
	if (!result)
		return (NULL);
	memcpy(result, "new", 4);
	return (result);
}

static char	*callback_failure(
	const void	*value,
	const char	*options
)
{
	(void)value;
	(void)options;
	errno = EIO;
	return (NULL);
}

static char	*count_option_callback(
	const void	*value,
	const char	*options
)
{
	char	*result;

	(void)value;
	(void)options;
	++g_option_calls;
	result = mem_alloc(3);
	if (result)
		memcpy(result, "ok", 3);
	return (result);
}

static char	*safe_echo(
	const char	*options
)
{
	char	*result;
	size_t	length;

	length = strlen(options);
	result = mem_alloc(length + 1);
	if (result)
		memcpy(result, options, length + 1);
	return (result);
}

static char	*safe_fail(
	const char	*options
)
{
	(void)options;
	errno = EIO;
	return (NULL);
}

static void	*count_alloc(
	size_t	size
)
{
	++g_counter->allocations;
	return (malloc(size));
}

static void	*count_realloc(
	void	*ptr,
	size_t	new_size
)
{
	if (!ptr)
		++g_counter->allocations;
	return (realloc(ptr, new_size));
}

static void	count_free(
	void	*ptr
)
{
	if (g_counter)
		++g_counter->frees;
	free(ptr);
}

static void	*fail_alloc(
	size_t	size
)
{
	(void)size;
	return (NULL);
}

static void	*fail_after_alloc(
	size_t	size
)
{
	void	*result;

	++g_fail_after->attempts;
	if (g_fail_after->attempts > g_fail_after->limit)
		return (NULL);
	result = malloc(size);
	if (result)
		++g_fail_after->successes;
	return (result);
}

static void	fail_after_free(
	void	*ptr
)
{
	++g_fail_after->frees;
	free(ptr);
}

static char	*call_vformat(
	const char	*format,
	...
)
{
	va_list	list;
	char	*result;

	va_start(list, format);
	result = genesis_vformat(format, list);
	va_end(list);
	return (result);
}

static size_t	call_vsformat(
	char		*output,
	size_t		size,
	const char	*format,
	...
)
{
	va_list	list;
	size_t	result;

	va_start(list, format);
	result = genesis_vsformat(output, size, format, list);
	va_end(list);
	return (result);
}

static int	scenario_mem_alloc_contract(
	int		argc,
	char	**argv
)
{
	char	*block;

	(void)argc;
	(void)argv;
	ctl_begin();
	errno = 0;
	ctl_bool("zero_null", mem_alloc(0) == NULL);
	ctl_status("zero_errno", errno);
	errno = 0;
	ctl_bool("huge_null", mem_alloc(SIZE_MAX) == NULL);
	ctl_status("huge_errno", errno);
	block = mem_alloc(4);
	ctl_bool("small_allocated", block != NULL);
	if (block)
		memcpy(block, "yes", 4);
	print_result("small_content", block);
	ctl_end();
	return (0);
}

static int	scenario_basics(
	int		argc,
	char	**argv
)
{
	char	*result;

	(void)argc;
	(void)argv;
	ctl_begin();
	result = genesis_format("%s %d %#x %04u %%", "hi", -12, 42u, 7u);
	ctl_bool("mixed_allocated", result != NULL);
	print_result("mixed", result);
	print_result("width_precision",
		genesis_format("%+8.3d/%-6.3s", 12, "hello"));
	ctl_end();
	return (0);
}

static int	scenario_fixed(
	int		argc,
	char	**argv
)
{
	char	out[4];

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_uint("truncated_length", genesis_sformat(out, sizeof(out), "%s",
		"hello"));
	ctl_str("truncated", out);
	ctl_uint("measure_length", genesis_sformat(NULL, 0, "%d", 123));
	ctl_uint("empty_length", genesis_sformat(out, sizeof(out), ""));
	ctl_str("empty", out);
	ctl_end();
	return (0);
}

static int	scenario_tags(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set", genesis_format_set("ITEM", custom));
	print_result("formatted",
		genesis_format("[%{ITEM:one:two}]", (void *)"value"));
	ctl_status("rm", genesis_format_rm("ITEM"));
	ctl_status("rm_again", genesis_format_rm("ITEM"));
	errno = 0;
	ctl_bool("removed_null",
		genesis_format("%{ITEM}", (void *)"value") == NULL);
	ctl_status("removed_errno", errno);
	ctl_end();
	return (0);
}

static int	scenario_safe_callbacks(
	int		argc,
	char	**argv
)
{
	char	output[8];
	char	*result;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set_safe", _format_set_safe("SAFE", safe_echo));
	print_result("expanded_options",
		genesis_format("[%{SAFE:%s}|%d]", "ready", 9));
	print_result("no_options", genesis_format("%{SAFE}%d", 9));
	ctl_uint("fixed_length", genesis_sformat(output, sizeof(output),
		"%{SAFE}-%d", 9));
	ctl_str("fixed", output);
	print_result("color_literal", genesis_format("%{COLOR:RED}%s", "tail"));
	print_result("color_expanded",
		genesis_format("%{COLOR:%s}%s", "RED", "tail"));
	ctl_status("set_custom", genesis_format_set("SAFE", custom));
	print_result("custom", genesis_format("%{SAFE:raw}", (void *)"value"));
	ctl_status("set_safe_again", _format_set_safe("SAFE", safe_echo));
	print_result("safe_again", genesis_format("%{SAFE:again}%d", 4));
	ctl_status("rm", genesis_format_rm("SAFE"));
	ctl_status("set_fail", _format_set_safe("SAFE_FAIL", safe_fail));
	errno = 0;
	result = genesis_format("%{SAFE_FAIL}%d", 9);
	ctl_bool("fail_null", result == NULL);
	ctl_status("fail_errno", errno);
	mem_free(result);
	ctl_status("rm_fail", genesis_format_rm("SAFE_FAIL"));
	ctl_status("set_null_tag", _format_set_safe(NULL, safe_echo));
	ctl_status("set_null_callback", _format_set_safe("SAFE", NULL));
	ctl_end();
	return (0);
}

static int	scenario_custom_options_order(
	int		argc,
	char	**argv
)
{
	char	output[32];
	char	*result;
	int		option_count = -1;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set", genesis_format_set("OPT_ORDER", custom));
	result = genesis_format("%{OPT_ORDER:%s-%d}:%s", "wide", 7,
		(void *)"item", "tail");
	ctl_bool("ordered_allocated", result != NULL);
	print_result("ordered", result);
	ctl_uint("fixed_length", genesis_sformat(output, sizeof(output),
		"%{OPT_ORDER:%s}", "short", (void *)"value"));
	ctl_str("fixed", output);
	result = genesis_format("[%{OPT_ORDER:%%/%*d}]", 3, 5, (void *)"value");
	ctl_bool("star_allocated", result != NULL);
	print_result("star", result);
	result = genesis_format("%{OPT_ORDER:pre%n%s}", &option_count, "late",
		(void *)"value");
	ctl_bool("count_allocated", result != NULL);
	ctl_int("option_count", option_count);
	print_result("count", result);
	ctl_status("rm", genesis_format_rm("OPT_ORDER"));
	ctl_end();
	return (0);
}

static int	scenario_uuid_options(
	int		argc,
	char	**argv
)
{
	UUID	*uuid;

	(void)argc;
	(void)argv;
	ctl_begin();
	uuid = genesis_uuid_read("018f0e12-3456-7abc-8def-0123456789ab");
	ctl_bool("read", uuid != NULL);
	print_result("default", genesis_format("%{UUID}", (void *)uuid));
	print_result("upper", genesis_format("%{UUID:upper}", (void *)uuid));
	print_result("compact", genesis_format("%{UUID:compact}", (void *)uuid));
	print_result("upper_compact",
		genesis_format("%{UUID:upper;compact}", (void *)uuid));
	print_result("compact_upper",
		genesis_format("%{UUID:compact;upper}", (void *)uuid));
	print_result("expanded",
		genesis_format("%{UUID:%s}", "compact;upper", (void *)uuid));
	print_result("null_uuid", genesis_format("%{UUID}", (void *)NULL));
	genesis_uuid_free(uuid);
	ctl_end();
	return (0);
}

static void	print_rejected(
	const char	*key,
	const char	*format,
	UUID		*uuid
)
{
	char	*result;

	ctl_object(key);
	errno = 0;
	result = genesis_format(format, (void *)uuid);
	ctl_bool("null", result == NULL);
	ctl_status("errno", errno);
	mem_free(result);
	ctl_object_end();
}

static int	scenario_uuid_invalid_options(
	int		argc,
	char	**argv
)
{
	UUID	*uuid;

	(void)argc;
	(void)argv;
	ctl_begin();
	uuid = genesis_uuid_read("018f0e12-3456-7abc-8def-0123456789ab");
	ctl_bool("read", uuid != NULL);
	print_rejected("unknown", "%{UUID:unknown}", uuid);
	print_rejected("trailing_separator", "%{UUID:upper;}", uuid);
	print_rejected("leading_separator", "%{UUID:;compact}", uuid);
	genesis_uuid_free(uuid);
	ctl_end();
	return (0);
}

static int	scenario_first_tag_after_empty_registry(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set", genesis_format_set("FIRST", custom));
	print_result("formatted",
		genesis_format("%{FIRST:ok}", (void *)"value"));
	ctl_status("rm", genesis_format_rm("FIRST"));
	ctl_status("set_again", genesis_format_set("FIRST", custom));
	ctl_status("rm_again", genesis_format_rm("FIRST"));
	ctl_end();
	return (0);
}

static int	scenario_errors(
	int		argc,
	char	**argv
)
{
	char	out[4] = "abc";

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set_colon", genesis_format_set("bad:name", custom));
	ctl_status("set_null", genesis_format_set(NULL, custom));
	ctl_uint("unknown_conversion", genesis_sformat(out, sizeof(out), "%q",
		1));
	ctl_str("unknown_conversion_output", out);
	ctl_bool("null_format_null", genesis_format(NULL) == NULL);
	ctl_status("null_format_errno", errno);
	ctl_end();
	return (0);
}

static int	scenario_floats_and_n(
	int		argc,
	char	**argv
)
{
	char	*result;
	int		count = -1;

	(void)argc;
	(void)argv;
	ctl_begin();
	result = genesis_format("%.2f/%g%n", 1.25, 2.0, &count);
	print_result("formatted", result);
	ctl_int("count", count);
	ctl_end();
	return (0);
}

static int	scenario_standard_boundaries(
	int		argc,
	char	**argv
)
{
	char	actual[128];
	char	*result;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_uint("flags_length", genesis_sformat(actual, sizeof(actual),
		"[%*.*d][%#08x][%#.0o]", -8, 4, -12, 42u, 0u));
	ctl_str("flags", actual);
	ctl_uint("zero_precision_length", genesis_sformat(actual,
		sizeof(actual), "[%+08d][%.0u][%-5c]", 42, 0u, 'Q'));
	ctl_str("zero_precision", actual);
	result = genesis_format("%lld/%zu/%p", (long long)-9223372036854775807LL,
		(size_t)123, (void *)actual);
	ctl_bool("long_size_pointer_allocated", result != NULL);
	mem_free(result);
	ctl_end();
	return (0);
}

static int	scenario_malformed(
	int		argc,
	char	**argv
)
{
	char	result[8] = "old";

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_uint("bad_length_modifier", genesis_sformat(result, sizeof(result),
		"%Ls", "a"));
	ctl_str("bad_length_modifier_output", result);
	ctl_uint("null_count", genesis_sformat(result, sizeof(result), "%n",
		(int *)NULL));
	ctl_str("null_count_output", result);
	ctl_uint("unterminated_tag", genesis_sformat(result, sizeof(result),
		"%{BROKEN", (void *)NULL));
	ctl_str("unterminated_tag_output", result);
	ctl_end();
	return (0);
}

static int	scenario_settings_contract(
	int		argc,
	char	**argv
)
{
	char	fixed[8];

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_bool("apply_set", genesis_format_settings.apply != NULL);
	genesis_format_settings.max_output = 12;
	print_result("before_apply", genesis_format("1234567890123"));
	ctl_status("apply", genesis_format_settings_apply());
	ctl_uint("over_limit", genesis_sformat(fixed, sizeof(fixed), "%s",
		"1234567890123"));
	ctl_status("over_limit_errno", errno);
	ctl_str("over_limit_output", fixed);
	genesis_format_settings.max_output = SIZE_MAX;
	ctl_status("apply_size_max", genesis_format_settings.apply());
	print_result("after_rejected_apply", genesis_format("within limit"));
	restore_format_defaults("restore");
	ctl_end();
	return (0);
}

static int	scenario_global_allocator(
	int		argc,
	char	**argv
)
{
	t_counting_allocator		counter = {0};
	t_genesis_global_settings	settings = {.allocator = {
		.alloc = count_alloc, .realloc = count_realloc, .free = count_free
	}};
	size_t						allocations;

	(void)argc;
	(void)argv;
	prime_builtins();
	ctl_begin();
	g_counter = &counter;
	G_SETTINGS = settings;
	ctl_status("set", genesis_format_set("GLOBAL", custom));
	ctl_bool("set_allocated", counter.allocations > 0);
	allocations = counter.allocations;
	print_result("formatted", genesis_format("%{GLOBAL:x}", (void *)"value"));
	ctl_bool("format_allocated", counter.allocations > allocations);
	mem_free_all();
	G_SETTINGS = g_libc_settings;
	ctl_status("rm", genesis_format_rm("GLOBAL"));
	ctl_bool("freed", counter.frees > 0);
	g_counter = NULL;
	ctl_end();
	return (0);
}

/** @brief Inside an array, print a non-zero status with its tag. */
static void	print_failure(
	const char	*tag,
	int			status
)
{
	if (!status)
		return ;
	ctl_object(NULL);
	ctl_str("tag", tag);
	ctl_status("status", status);
	ctl_object_end();
}

static int	scenario_registry_growth(
	int		argc,
	char	**argv
)
{
	char	tag[32];
	char	*result;
	int		i;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_array("set_failures");
	for (i = 0; i < 128; ++i)
	{
		snprintf(tag, sizeof(tag), "TAG_%d", i);
		print_failure(tag, genesis_format_set(tag, custom));
	}
	ctl_array_end();
	result = genesis_format("%{TAG_127:ready}", (void *)"hash");
	ctl_bool("last_allocated", result != NULL);
	print_result("last", result);
	ctl_array("rm_failures");
	for (i = 0; i < 128; ++i)
	{
		snprintf(tag, sizeof(tag), "TAG_%d", i);
		print_failure(tag, genesis_format_rm(tag));
	}
	ctl_array_end();
	ctl_end();
	return (0);
}

static int	scenario_va_forms(
	int		argc,
	char	**argv
)
{
	char	output[5];

	(void)argc;
	(void)argv;
	ctl_begin();
	print_result("vformat", call_vformat("%s:%d", "v", 9));
	ctl_status("set", genesis_format_set("VA_OPT", custom));
	print_result("vformat_tag", call_vformat("%{VA_OPT:%d}", 42,
		(void *)"value"));
	ctl_uint("vsformat_tag_length", call_vsformat(output, sizeof(output),
		"%{VA_OPT:%s}", "small", (void *)"v"));
	ctl_str("vsformat_tag", output);
	ctl_status("rm", genesis_format_rm("VA_OPT"));
	ctl_uint("vsformat_length", call_vsformat(output, sizeof(output), "%s",
		"abcdef"));
	ctl_str("vsformat", output);
	mem_free(NULL);
	ctl_end();
	return (0);
}

static int	scenario_strerror(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_str("success", genesis_format_strerror(0));
	ctl_str("unknown_tag", genesis_strerror(&genesis_format_error_module,
		-FORMAT_ERROR_UNKNOWN_TAG));
	ctl_bool("einval_set", genesis_format_strerror(EINVAL) != NULL);
	ctl_str("unknown_negative", genesis_format_strerror(-9999));
	ctl_end();
	return (0);
}

static int	scenario_registry_replace_and_invalid(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set", genesis_format_set("REPLACE", custom));
	ctl_status("replace", genesis_format_set("REPLACE", replacement));
	print_result("formatted", genesis_format("%{REPLACE}", (void *)"old"));
	ctl_status("rm", genesis_format_rm("REPLACE"));
	ctl_status("rm_colon", genesis_format_rm("bad:name"));
	ctl_status("rm_brace", genesis_format_rm("{bad"));
	ctl_status("set_brace", genesis_format_set("{bad", custom));
	ctl_status("set_null_callback", genesis_format_set("TAG", NULL));
	ctl_end();
	return (0);
}

static int	scenario_allocator_failure(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	settings = {.allocator = {
		.alloc = fail_alloc, .free = count_free
	}};
	char						*result;

	(void)argc;
	(void)argv;
	prime_builtins();
	ctl_begin();
	G_SETTINGS = settings;
	ctl_status("set", genesis_format_set("FAIL_NEW", custom));
	errno = 0;
	result = genesis_format("hello");
	ctl_bool("format_null", result == NULL);
	ctl_status("format_errno", errno);
	G_SETTINGS = g_libc_settings;
	mem_free(result);
	ctl_status("rm", genesis_format_rm("FAIL_NEW"));
	ctl_end();
	return (0);
}

static int	scenario_callback_failure(
	int		argc,
	char	**argv
)
{
	char	output[8] = "old";
	char	*result;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_status("set", genesis_format_set("ERROR", callback_failure));
	errno = 0;
	result = genesis_format("%{ERROR}", (void *)"x");
	ctl_bool("format_null", result == NULL);
	ctl_status("format_errno", errno);
	mem_free(result);
	ctl_uint("sformat", genesis_sformat(output, sizeof(output), "%{ERROR}",
		(void *)"x"));
	ctl_str("sformat_output", output);
	errno = 0;
	result = genesis_format("%{ERROR:%s}", "expanded", (void *)"x");
	ctl_bool("expanded_null", result == NULL);
	ctl_status("expanded_errno", errno);
	mem_free(result);
	ctl_status("rm", genesis_format_rm("ERROR"));
	ctl_end();
	return (0);
}

static void	print_option_error(
	const char	*key,
	char		*result,
	int			error
)
{
	ctl_object(key);
	ctl_bool("null", result == NULL);
	ctl_status("errno", error);
	ctl_int("callback_calls", g_option_calls);
	ctl_object_end();
	mem_free(result);
}

static int	scenario_custom_option_errors(
	int		argc,
	char	**argv
)
{
	t_genesis_global_settings	saved_settings = G_SETTINGS;
	char						output[16] = "old";
	char						*result;

	(void)argc;
	(void)argv;
	prime_builtins();
	ctl_begin();
	g_option_calls = 0;
	ctl_status("set", genesis_format_set("OPT_ERROR", count_option_callback));
	errno = 0;
	result = genesis_format("%{OPT_ERROR:%q}", (void *)"value");
	print_option_error("unknown_conversion", result, errno);
	errno = 0;
	ctl_object("null_string");
	ctl_uint("length", genesis_sformat(output, sizeof(output),
		"%{OPT_ERROR:%s}", (char *)NULL, (void *)"value"));
	ctl_status("errno", errno);
	ctl_str("output", output);
	ctl_int("callback_calls", g_option_calls);
	ctl_object_end();
	genesis_format_settings.max_output = 3;
	ctl_status("apply_limit", genesis_format_settings.apply());
	errno = 0;
	result = genesis_format("%{OPT_ERROR:%s}", "long", (void *)"value");
	print_option_error("over_limit", result, errno);
	restore_format_defaults("restore");
	G_SETTINGS.allocator.alloc = fail_alloc;
	errno = 0;
	result = genesis_format("%{OPT_ERROR:text}", (void *)"value");
	G_SETTINGS = saved_settings;
	print_option_error("allocation_failure", result, errno);
	ctl_status("rm", genesis_format_rm("OPT_ERROR"));
	ctl_end();
	return (0);
}

static int	scenario_standard_conversion_matrix(
	int		argc,
	char	**argv
)
{
	char	actual[256];
	wchar_t	wide[] = L"wide";
	short	count = -1;
	ssize_t	size_count = -1;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_uint("integers_length", genesis_sformat(actual, sizeof(actual),
		"%hhd/%hu/%jd/%zu/%td/%llX", (int)-12, (unsigned int)65530,
		(intmax_t)-123, (size_t)42, (ptrdiff_t)-7,
		(unsigned long long)0xABCD));
	ctl_str("integers", actual);
	ctl_uint("floats_wide_length", genesis_sformat(actual, sizeof(actual),
		"%.2Lf/%a/%E/%G/%ls/%lc", (long double)1.25, 2.0, 3.0, 4.0, wide,
		(wint_t)L'Q'));
	ctl_str("floats_wide", actual);
	ctl_uint("short_count_length", genesis_sformat(actual, sizeof(actual),
		"abc%hn", &count));
	ctl_int("short_count", count);
	ctl_str("short_count_output", actual);
	ctl_uint("size_count_length", genesis_sformat(actual, sizeof(actual),
		"abc%zn", &size_count));
	ctl_int("size_count", size_count);
	ctl_uint("one_byte_length", genesis_sformat(actual, 1, "%s", "abc"));
	ctl_str("one_byte", actual);
	ctl_end();
	return (0);
}

static int	scenario_settings_defaults_and_zero(
	int		argc,
	char	**argv
)
{
	char	*result;

	(void)argc;
	(void)argv;
	ctl_begin();
	print_result("default", genesis_format("ok"));
	genesis_format_settings.max_output = 0;
	ctl_status("apply_zero", genesis_format_settings.apply());
	print_result("empty", genesis_format(""));
	errno = 0;
	result = genesis_format("x");
	ctl_bool("over_zero_null", result == NULL);
	ctl_status("over_zero_errno", errno);
	mem_free(result);
	restore_format_defaults("restore");
	print_result("restored", genesis_format("x"));
	ctl_end();
	return (0);
}

static void	print_partial(
	const char				*key,
	t_fail_after_allocator	*counter,
	size_t					limit
)
{
	t_genesis_global_settings	settings = {.allocator = {
		.alloc = fail_after_alloc, .realloc = NULL, .free = fail_after_free
	}};

	ctl_object(key);
	G_SETTINGS = settings;
	counter->attempts = 0;
	counter->limit = limit;
	ctl_status("set", genesis_format_set("PARTIAL", replacement));
	G_SETTINGS = g_libc_settings;
	ctl_bool("balanced", counter->successes == counter->frees);
	ctl_object_end();
}

static int	scenario_registry_allocation_failures(
	int		argc,
	char	**argv
)
{
	t_fail_after_allocator	counter = {0};

	(void)argc;
	(void)argv;
	prime_builtins();
	ctl_begin();
	ctl_array("rm_builtins");
	ctl_status(NULL, genesis_format_rm(GENESIS_FORMAT_BLTN_COLOR));
	ctl_status(NULL, genesis_format_rm(GENESIS_FORMAT_UUID));
	ctl_status(NULL, genesis_format_rm(GENESIS_FORMAT_JSON));
	ctl_status(NULL, genesis_format_rm(GENESIS_FORMAT_TOML));
	ctl_array_end();
	g_fail_after = &counter;
	ctl_status("set_base", genesis_format_set("BASE", replacement));
	print_partial("alloc_limit_1", &counter, 1);
	print_result("base_kept", genesis_format("%{BASE}", (void *)"ignored"));
	ctl_status("rm_base", genesis_format_rm("BASE"));
	print_partial("alloc_limit_2", &counter, 2);
	ctl_status("rm_partial", genesis_format_rm("PARTIAL"));
	ctl_end();
	return (0);
}

static int	scenario_builtin_structured_pretty(
	int		argc,
	char	**argv
)
{
	JSON	*json = json_load_str("{\"a\": 1, \"b\": [2]}");
	TOML	*toml = toml_load_str("a = 1\n[s]\nb = 2\n");

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_bool("json_loaded", json != NULL);
	ctl_bool("toml_loaded", toml != NULL);
	ctl_object("json");
	print_result("stringify_2", json_stringify(json, 2));
	print_result("param_2", genesis_format_builtin_json(json, "2"));
	print_result("stringify_0", json_stringify(json, 0));
	print_result("param_2x", genesis_format_builtin_json(json, "2x"));
	ctl_object_end();
	ctl_object("toml");
	print_result("stringify_2", toml_stringify(toml, 2));
	print_result("param_2", genesis_format_builtin_toml(toml, "2"));
	print_result("stringify_0", toml_stringify(toml, 0));
	print_result("param_abc", genesis_format_builtin_toml(toml, "abc"));
	ctl_object_end();
	json_unload(json);
	toml_unload(toml);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"mem_alloc_contract", scenario_mem_alloc_contract},
	{"basics", scenario_basics},
	{"fixed", scenario_fixed},
	{"tags", scenario_tags},
	{"safe_callbacks", scenario_safe_callbacks},
	{"custom_options_order", scenario_custom_options_order},
	{"uuid_options", scenario_uuid_options},
	{"uuid_invalid_options", scenario_uuid_invalid_options},
	{"first_tag_after_empty_registry",
		scenario_first_tag_after_empty_registry},
	{"errors", scenario_errors},
	{"floats_and_n", scenario_floats_and_n},
	{"standard_boundaries", scenario_standard_boundaries},
	{"malformed", scenario_malformed},
	{"settings_contract", scenario_settings_contract},
	{"global_allocator", scenario_global_allocator},
	{"registry_growth", scenario_registry_growth},
	{"va_forms", scenario_va_forms},
	{"strerror", scenario_strerror},
	{"registry_replace_and_invalid", scenario_registry_replace_and_invalid},
	{"allocator_failure", scenario_allocator_failure},
	{"callback_failure", scenario_callback_failure},
	{"custom_option_errors", scenario_custom_option_errors},
	{"standard_conversion_matrix", scenario_standard_conversion_matrix},
	{"settings_defaults_and_zero", scenario_settings_defaults_and_zero},
	{"registry_allocation_failures",
		scenario_registry_allocation_failures},
	{"builtin_structured_pretty", scenario_builtin_structured_pretty},
	{NULL, NULL}
};

/* ----| Public     |----- */

int	main(
	int		argc,
	char	**argv
)
{
	int	status;

	status = ctl_main(g_scenarios, argc, argv);
	release_builtins();
	return (status);
}
