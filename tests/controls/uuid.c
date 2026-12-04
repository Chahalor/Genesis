/**
 * @file uuid.c
 * @brief Control program for lib/types/uuid, its settings and errors.
 * @details Each scenario prints the observed results; tests/cases/uuid
 * holds the expected values.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <time.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/types/uuid.h"
#include "genesis/types/uuid/setting.h"
#include "genesis/memory.h"
#include "genesis/core/setting/setting.h"
#include "genesis/error.h"

/* ----| Internals  |----- */

#define COLLISION_COUNT	10000

static size_t	g_random_calls;

/** @brief Random source that returns at most 3 bytes of 0xaa per call. */
static ssize_t	short_random(
	void			*output,
	size_t			size,
	unsigned int	flags
)
{
	(void)flags;
	g_random_calls++;
	if (size > 3)
		size = 3;
	memset(output, 0xaa, size);
	return ((ssize_t)size);
}

static ssize_t	failed_random(
	void			*output,
	size_t			size,
	unsigned int	flags
)
{
	(void)output;
	(void)size;
	(void)flags;
	errno = EIO;
	return (-1);
}

static ssize_t	empty_random(
	void			*output,
	size_t			size,
	unsigned int	flags
)
{
	(void)output;
	(void)size;
	(void)flags;
	return (0);
}

static void	*failed_alloc(
	size_t	size
)
{
	(void)size;
	return (NULL);
}

/** @brief Decode the 48-bit millisecond timestamp of a v7 UUID text. */
static uint64_t	uuid_milliseconds(
	const char	*text
)
{
	char	timestamp[13];

	memcpy(timestamp, text, 8);
	memcpy(timestamp + 8, text + 9, 4);
	timestamp[12] = '\0';
	return (strtoull(timestamp, NULL, 16));
}

/** @brief Wall clock in milliseconds; 0 when the clock is unavailable. */
static uint64_t	current_milliseconds(void)
{
	struct timespec	now;

	if (clock_gettime(CLOCK_REALTIME, &now) != 0)
		return (0);
	return ((uint64_t)now.tv_sec * 1000u
		+ (uint64_t)now.tv_nsec / 1000000u);
}

static int	compare_uuid_text(
	const void	*left,
	const void	*right
)
{
	return (strcmp(left, right));
}

static int	sign(
	int	value
)
{
	return ((value > 0) - (value < 0));
}

/** @brief Print the text of a UUID (NULL prints the nil UUID). */
static void	print_text(
	const char	*key,
	const UUID	*uuid
)
{
	char	*text;

	text = genesis_uuid_stringify(uuid);
	ctl_str(key, text);
	mem_free(text);
}

static int	scenario_generate_v7_short_random(
	int		argc,
	char	**argv
)
{
	t_genesis_uuid_setting	saved = genesis_uuid_setting;
	uint64_t				before;
	uint64_t				after;
	UUID					*uuid;
	char					*text;

	(void)argc;
	(void)argv;
	ctl_begin();
	genesis_uuid_setting.getrandom = short_random;
	ctl_status("apply", genesis_uuid_setting.apply());
	g_random_calls = 0;
	before = current_milliseconds();
	uuid = genesis_uuid();
	after = current_milliseconds();
	ctl_bool("uuid_allocated", uuid != NULL);
	ctl_bool("random_called_several_times", g_random_calls > 1);
	ctl_int("version", genesis_uuid_version(uuid));
	text = genesis_uuid_stringify(uuid);
	ctl_bool("text_allocated", text != NULL);
	if (text)
	{
		ctl_bool("timestamp_after_start", uuid_milliseconds(text) >= before);
		ctl_bool("timestamp_before_end", uuid_milliseconds(text) <= after);
		ctl_uint("text_length", strlen(text));
	}
	ctl_str("text", text);
	mem_free(text);
	genesis_uuid_free(uuid);
	genesis_uuid_setting = saved;
	ctl_status("restore", genesis_uuid_settings_apply());
	ctl_end();
	return (0);
}

static int	scenario_no_collisions(
	int		argc,
	char	**argv
)
{
	t_genesis_uuid_setting	saved = genesis_uuid_setting;
	char					(*values)[UUID_STRING_SIZE];
	size_t					generated;
	size_t					duplicates;
	UUID					*uuid;
	char					*text;
	size_t					i;

	(void)argc;
	(void)argv;
	values = malloc(COLLISION_COUNT * sizeof(*values));
	if (!values)
		return (2);
	generated = 0;
	duplicates = 0;
	ctl_begin();
	genesis_uuid_setting.default_version = 7;
	genesis_uuid_setting.getrandom = getrandom;
	ctl_status("apply", genesis_uuid_setting.apply());
	for (i = 0; i < COLLISION_COUNT; ++i)
	{
		uuid = genesis_uuid();
		text = genesis_uuid_stringify(uuid);
		if (uuid && text)
			memcpy(values[generated++], text, UUID_STRING_SIZE);
		mem_free(text);
		genesis_uuid_free(uuid);
	}
	qsort(values, generated, sizeof(*values), compare_uuid_text);
	for (i = 1; i < generated; ++i)
		if (strcmp(values[i - 1], values[i]) == 0)
			duplicates++;
	ctl_uint("requested", COLLISION_COUNT);
	ctl_uint("generated", generated);
	ctl_uint("duplicates", duplicates);
	genesis_uuid_setting = saved;
	ctl_status("restore", genesis_uuid_setting.apply());
	ctl_end();
	free(values);
	return (0);
}

/** @brief argv[0]: text to parse with genesis_uuid_read(). */
static int	scenario_read(
	int		argc,
	char	**argv
)
{
	UUID	*uuid;

	if (argc != 1)
		return (2);
	errno = 0;
	uuid = genesis_uuid_read(argv[0]);
	ctl_begin();
	ctl_bool("uuid_null", uuid == NULL);
	ctl_status("errno", errno);
	if (uuid)
	{
		ctl_int("version", genesis_uuid_version(uuid));
		print_text("text", uuid);
	}
	genesis_uuid_free(uuid);
	ctl_end();
	return (0);
}

/** @brief argv[0]: initial valid text, argv[1]: text to read into it. */
static int	scenario_read_set(
	int		argc,
	char	**argv
)
{
	UUID	*uuid;

	if (argc != 2)
		return (2);
	uuid = genesis_uuid_read(argv[0]);
	if (!uuid)
		return (2);
	ctl_begin();
	ctl_status("status", genesis_uuid_read_set(uuid, argv[1]));
	print_text("text", uuid);
	ctl_end();
	genesis_uuid_free(uuid);
	return (0);
}

static int	scenario_stringify_null(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	print_text("text", NULL);
	ctl_end();
	return (0);
}

static int	scenario_failed_settings_are_atomic(
	int		argc,
	char	**argv
)
{
	t_genesis_uuid_setting	saved = genesis_uuid_setting;
	UUID					*uuid;
	UUID					*generated;

	(void)argc;
	(void)argv;
	uuid = genesis_uuid_read("ffffffff-ffff-ffff-ffff-ffffffffffff");
	ctl_begin();
	ctl_bool("uuid_allocated", uuid != NULL);
	if (!uuid)
	{
		ctl_end();
		return (0);
	}
	genesis_uuid_setting.getrandom = failed_random;
	ctl_status("apply_failed_random", genesis_uuid_setting.apply());
	ctl_status("set_failed_random", genesis_uuid_set(uuid));
	print_text("text_after_failed_set", uuid);
	errno = 0;
	generated = genesis_uuid();
	ctl_bool("generate_null", generated == NULL);
	ctl_status("generate_errno", errno);
	genesis_uuid_free(generated);
	genesis_uuid_setting.default_version = 4;
	ctl_status("apply_version_4", genesis_uuid_setting.apply());
	ctl_status("set_after_version_4", genesis_uuid_set(uuid));
	genesis_uuid_setting.default_version = 7;
	genesis_uuid_setting.getrandom = NULL;
	ctl_status("apply_null_random", genesis_uuid_setting.apply());
	ctl_status("set_after_null_random", genesis_uuid_set(uuid));
	genesis_uuid_setting.getrandom = empty_random;
	ctl_status("apply_empty_random", genesis_uuid_setting.apply());
	ctl_status("set_empty_random", genesis_uuid_set(uuid));
	print_text("text_after_empty_random", uuid);
	genesis_uuid_setting = saved;
	ctl_status("restore", genesis_uuid_setting.apply());
	genesis_uuid_free(uuid);
	ctl_end();
	return (0);
}

static int	scenario_invalid_generation_arguments(
	int		argc,
	char	**argv
)
{
	UUID	*generated;

	(void)argc;
	(void)argv;
	ctl_begin();
	errno = 0;
	generated = genesis_uuid_generate(4);
	ctl_bool("generate_4_null", generated == NULL);
	ctl_status("generate_4_errno", errno);
	genesis_uuid_free(generated);
	ctl_status("set_null", genesis_uuid_set(NULL));
	genesis_uuid_free(NULL);
	ctl_bool("free_null_returned", 1);
	ctl_end();
	return (0);
}

static int	scenario_compare(
	int		argc,
	char	**argv
)
{
	UUID	*low;
	UUID	*high;

	(void)argc;
	(void)argv;
	low = genesis_uuid_read("00000000-0000-0000-0000-000000000000");
	high = genesis_uuid_read("ffffffff-ffff-ffff-ffff-ffffffffffff");
	ctl_begin();
	ctl_bool("low_allocated", low != NULL);
	ctl_bool("high_allocated", high != NULL);
	if (low && high)
	{
		ctl_int("low_low", sign(genesis_uuid_cmp(low, low)));
		ctl_int("low_high", sign(genesis_uuid_cmp(low, high)));
		ctl_int("high_low", sign(genesis_uuid_cmp(high, low)));
		ctl_int("null_null", sign(genesis_uuid_cmp(NULL, NULL)));
		ctl_int("null_low", sign(genesis_uuid_cmp(NULL, low)));
	}
	genesis_uuid_free(low);
	genesis_uuid_free(high);
	ctl_end();
	return (0);
}

static int	scenario_null_arguments(
	int		argc,
	char	**argv
)
{
	UUID	*uuid;

	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_int("version_null", genesis_uuid_version(NULL));
	ctl_status("read_set_null", genesis_uuid_read_set(NULL, "bad"));
	errno = 0;
	uuid = genesis_uuid_read(NULL);
	ctl_bool("read_null_null", uuid == NULL);
	ctl_status("read_null_errno", errno);
	genesis_uuid_free(uuid);
	ctl_end();
	return (0);
}

static int	scenario_allocation_failure(
	int		argc,
	char	**argv
)
{
	void	*(*old_alloc)(size_t);
	UUID	*uuid;
	char	*text;
	int		uuid_errno;
	int		text_errno;

	(void)argc;
	(void)argv;
	old_alloc = G_SETTINGS.allocator.alloc;
	mem_free_all();
	G_SETTINGS.allocator.alloc = failed_alloc;
	errno = 0;
	uuid = genesis_uuid();
	uuid_errno = errno;
	errno = 0;
	text = genesis_uuid_stringify(NULL);
	text_errno = errno;
	G_SETTINGS.allocator.alloc = old_alloc;
	ctl_begin();
	ctl_bool("uuid_null", uuid == NULL);
	ctl_status("uuid_errno", uuid_errno);
	ctl_bool("text_null", text == NULL);
	ctl_status("text_errno", text_errno);
	ctl_end();
	genesis_uuid_free(uuid);
	mem_free(text);
	mem_free_all();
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
	ctl_str("message", genesis_uuid_strerror(code));
	ctl_str("libc_message", code > 0 ? strerror(code) : NULL);
	ctl_str("dispatched", genesis_strerror(&genesis_uuid_error_module, code));
	ctl_end();
	return (0);
}

static int	scenario_error_codes(
	int		argc,
	char	**argv
)
{
	(void)argc;
	(void)argv;
	ctl_begin();
	ctl_int("invalid_format", -UUID_ERROR_INVALID_FORMAT);
	ctl_int("unsupported_version", -UUID_ERROR_UNSUPPORTED_VERSION);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"generate_v7_short_random", scenario_generate_v7_short_random},
	{"no_collisions", scenario_no_collisions},
	{"read", scenario_read},
	{"read_set", scenario_read_set},
	{"stringify_null", scenario_stringify_null},
	{"failed_settings_are_atomic", scenario_failed_settings_are_atomic},
	{"invalid_generation_arguments", scenario_invalid_generation_arguments},
	{"compare", scenario_compare},
	{"null_arguments", scenario_null_arguments},
	{"allocation_failure", scenario_allocation_failure},
	{"strerror", scenario_strerror},
	{"error_codes", scenario_error_codes},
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
