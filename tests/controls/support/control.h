/**
 * @file control.h
 * @brief Shared harness for Genesis control programs driven by Probe.
 * @details Scope: tests only. A control program exposes named scenarios.
 * `<control> <scenario> [args...]` runs one scenario, which exercises a
 * Genesis API and prints the observed values as one JSON object on stdout.
 * Expected values live in the Probe cases (tests/cases), never in C.
 *
 * Exit codes: the scenario's return value (0 normally), 2 for an unknown
 * scenario or a usage error.
 */
#ifndef GENESIS_TESTS_CONTROL_H
# define GENESIS_TESTS_CONTROL_H

# pragma once

/* ************************************************************************** */
/*                                 Headers                                    */
/* ************************************************************************** */

/* -----| Systems   |----- */
# include <stddef.h>

/* ************************************************************************** */
/*                                 Typedefs                                   */
/* ************************************************************************** */

typedef struct s_ctl_scenario	t_ctl_scenario;

/* ************************************************************************** */
/*                                 Structs                                    */
/* ************************************************************************** */

/** @brief One named scenario; argv excludes the program and scenario name. */
struct s_ctl_scenario
{
	const char	*name;
	int			(*run)(
		int		argc,
		char	**argv
	);
};

/* ************************************************************************** */
/*                                 Prototypes                                 */
/* ************************************************************************** */

/**
 * @brief Dispatch argv[1] to the matching scenario of a NULL-terminated table.
 * @return The scenario's return value, or 2 for an unknown scenario. With
 * `--list`, prints the scenario names and returns 0.
 * @par Example
 * @code{.c}
 * int main(int argc, char **argv) { return (ctl_main(g_scenarios, argc, argv)); }
 * @endcode
 */
int		ctl_main(
	const t_ctl_scenario	*table,
	int						argc,
	char					**argv
);

/**
 * @name JSON output
 * @brief Build the single JSON object printed by a scenario.
 * @details ctl_begin() opens the root object and ctl_end() closes it and
 * flushes stdout. Keys are written as given (no escaping); string values
 * are escaped and NULL strings print as null. Calls nest with
 * ctl_object()/ctl_array() and their _end counterparts. Inside an array,
 * pass NULL as key.
 * @par Example
 * @code{.c}
 * ctl_begin();
 * ctl_status("init", core_buffer_init(&buffer, 0));
 * ctl_bool("bytes_null", buffer.bytes == NULL);
 * ctl_end();
 * @endcode
 */
/** @{ */
void	ctl_begin(void);
void	ctl_end(void);
void	ctl_object(
	const char	*key
);
void	ctl_object_end(void);
void	ctl_array(
	const char	*key
);
void	ctl_array_end(void);
void	ctl_int(
	const char	*key,
	long long	value
);
void	ctl_uint(
	const char			*key,
	unsigned long long	value
);
void	ctl_bool(
	const char	*key,
	int			value
);
void	ctl_null(
	const char	*key
);
void	ctl_str(
	const char	*key,
	const char	*value
);
void	ctl_mem(
	const char	*key,
	const void	*bytes,
	size_t		length
);
/** @} */

/**
 * @brief Print a Genesis status code symbolically.
 * @details 0 prints "OK", a known positive errno prints its macro name
 * ("EINVAL", "ENOMEM"...), other positive codes print "errno:<n>", and a
 * negative module code prints the integer itself.
 */
void	ctl_status(
	const char	*key,
	int			code
);

#endif	// GENESIS_TESTS_CONTROL_H
