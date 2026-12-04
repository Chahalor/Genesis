/**
 * @file utilities.c
 * @brief Control program for lib/random and lib/times.
 * @details Each scenario prints the observed results; tests/cases/utilities
 * holds the expected values.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/random.h"
#include "genesis/times.h"
#include "genesis/memory.h"

/* ----| Internals  |----- */

/**
 * @brief genesis_randint over extreme and reversed bounds, then degenerate ranges.
 */
static int	scenario_randint_bounds(
	int		argc,
	char	**argv
)
{
	int	value;
	int	full_ok;
	int	reversed_ok;
	int	i;

	(void)argv;
	if (argc != 0)
		return (2);
	full_ok = 1;
	reversed_ok = 1;
	srand(123);
	i = 0;
	while (i < 100)
	{
		value = genesis_randint(INT_MIN, INT_MAX);
		if (!(value >= INT_MIN && value <= INT_MAX))
			full_ok = 0;
		value = genesis_randint(10, -10);
		if (!(value >= -10 && value <= 10))
			reversed_ok = 0;
		i++;
	}

	ctl_begin();
	ctl_bool("full_range_in_bounds", full_ok);
	ctl_bool("reversed_range_in_bounds", reversed_ok);
	ctl_int("min_min", genesis_randint(INT_MIN, INT_MIN));
	ctl_int("max_max", genesis_randint(INT_MAX, INT_MAX));
	ctl_end();
	return (0);
}

/**
 * @brief genesis_rand_range(10, -3, 3): bounds of each value and zero sentinel.
 */
static int	scenario_rand_range(
	int		argc,
	char	**argv
)
{
	int		*values;
	int		in_bounds;
	size_t	i;

	(void)argv;
	if (argc != 0)
		return (2);
	values = genesis_rand_range(10, -3, 3);
	ctl_begin();
	ctl_bool("non_null", values != NULL);
	if (values)
	{
		in_bounds = 1;
		i = 0;
		while (i < 10)
		{
			if (!(values[i] >= -3 && values[i] <= 3))
				in_bounds = 0;
			i++;
		}

		ctl_bool("in_bounds", in_bounds);
		ctl_int("sentinel", values[10]);
		mem_free(values);
	}

	ctl_end();
	return (0);
}

/**
 * @brief genesis_time_convert_checked on valid conversions (3600 s, 0 s to hours).
 */
static int	scenario_convert_checked_valid(
	int		argc,
	char	**argv
)
{
	time_t	result;

	(void)argv;
	if (argc != 0)
		return (2);
	result = 11;
	ctl_begin();
	ctl_status("hour_status", genesis_time_convert_checked(3600, time_unity_sec,
			time_unity_hour, &result));
	ctl_int("hour_result", (long long)result);
	ctl_status("zero_status", genesis_time_convert_checked(0, time_unity_sec,
			time_unity_hour, &result));
	ctl_int("zero_result", (long long)result);
	ctl_end();
	return (0);
}

/**
 * @brief genesis_time_convert_checked on an unknown unit and a NULL result.
 */
static int	scenario_convert_checked_invalid(
	int		argc,
	char	**argv
)
{
	time_t	result;

	(void)argv;
	if (argc != 0)
		return (2);
	result = 11;
	ctl_begin();
	ctl_status("bad_unit_status", genesis_time_convert_checked(1, 255,
			time_unity_sec, &result));
	ctl_int("bad_unit_result", (long long)result);
	ctl_status("null_result_status", genesis_time_convert_checked(1, time_unity_sec,
			time_unity_ns, NULL));
	ctl_end();
	return (0);
}

/**
 * @brief genesis_time_convert_checked at INT64_MAX: day->ns overflows, sec->hour fits.
 */
static int	scenario_convert_checked_limits(
	int		argc,
	char	**argv
)
{
	time_t	result;

	(void)argv;
	if (argc != 0)
		return (2);
	result = 11;
	ctl_begin();
	ctl_status("overflow_status", genesis_time_convert_checked((time_t)INT64_MAX,
			time_unity_day, time_unity_ns, &result));
	ctl_int("overflow_result", (long long)result);
	ctl_status("large_status", genesis_time_convert_checked((time_t)INT64_MAX,
			time_unity_sec, time_unity_hour, &result));
	ctl_bool("large_result_positive", result > 0);
	ctl_end();
	return (0);
}

/**
 * @brief genesis_time_convert errno reporting: valid zero, then an unknown unit.
 */
static int	scenario_convert_errno(
	int		argc,
	char	**argv
)
{
	time_t	value;
	int		saved_errno;

	(void)argv;
	if (argc != 0)
		return (2);
	ctl_begin();
	errno = 0;
	value = genesis_time_convert(0, time_unity_sec, time_unity_hour);
	saved_errno = errno;
	ctl_int("zero_value", (long long)value);
	ctl_status("zero_errno", saved_errno);
	errno = 0;
	value = genesis_time_convert(1, 255, time_unity_hour);
	saved_errno = errno;
	ctl_int("bad_unit_value", (long long)value);
	ctl_status("bad_unit_errno", saved_errno);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"randint_bounds", scenario_randint_bounds},
	{"rand_range", scenario_rand_range},
	{"convert_checked_valid", scenario_convert_checked_valid},
	{"convert_checked_invalid", scenario_convert_checked_invalid},
	{"convert_checked_limits", scenario_convert_checked_limits},
	{"convert_errno", scenario_convert_errno},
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
