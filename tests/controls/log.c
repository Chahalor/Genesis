/**
 * @file log.c
 * @brief Control program for lib/interface/log (init and perror reports).
 * @details Each scenario prints the observed results; tests/cases/log holds
 * the expected values.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <string.h>
#include <unistd.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/interface/log.h"
#include "genesis/interface/log/_internal_/_log.h"

/* ----| Internals  |----- */

/**
 * @brief log_init status with NULL and valid data, then the stored limit.
 */
static int	scenario_init_status(
	int		argc,
	char	**argv
)
{
	t_log_init	init = {.display_limit = log_other};

	(void)argv;
	if (argc != 0)
		return (2);
	ctl_begin();
	ctl_int("init_null", log_init(NULL));
	ctl_status("init_valid", log_init(&init));
	ctl_int("display_limit", _log_config(NULL)->display_limit);
	ctl_end();
	return (0);
}

/**
 * @brief logs_perror_report writes "summary: strerror(errno)" to the error fd.
 */
static int	scenario_perror_summary(
	int		argc,
	char	**argv
)
{
	int				pipefd[2];
	char			output[1024];
	ssize_t			size;
	int				status;
	t_log_report	report = {.level = log_error, .summary = "open"};

	(void)argv;
	if (argc != 0)
		return (2);
	memset(output, 0, sizeof(output));
	ctl_begin();
	ctl_status("pipe", pipe(pipefd));
	_log_config(NULL)->fd[log_error] = pipefd[1];
	_log_config(NULL)->display_limit = log_other;
	errno = ENOENT;
	status = logs_perror_report(&report);
	ctl_status("perror", status);
	ctl_str("summary", report.summary);
	close(pipefd[1]);
	size = read(pipefd[0], output, sizeof(output) - 1);
	ctl_bool("output_nonempty", size > 0);
	ctl_str("output", output);
	close(pipefd[0]);
	ctl_end();
	return (0);
}

/**
 * @brief logs_perror_report with a NULL summary and no error destination.
 */
static int	scenario_perror_null_summary(
	int		argc,
	char	**argv
)
{
	int				status;
	t_log_report	report = {.level = log_error, .summary = NULL};

	(void)argv;
	if (argc != 0)
		return (2);
	_log_config(NULL)->fd[log_error] = -1;
	_log_config(NULL)->display_limit = log_other;
	errno = ENOENT;
	status = logs_perror_report(&report);
	ctl_begin();
	ctl_status("perror", status);
	ctl_bool("summary_null", report.summary == NULL);
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"init_status", scenario_init_status},
	{"perror_summary", scenario_perror_summary},
	{"perror_null_summary", scenario_perror_null_summary},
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
