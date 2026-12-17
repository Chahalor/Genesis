/**
 * @file log.c
 * @brief Control program for lib/interface/log: layouts, levels, errno
 * elements, scopes, dumps, sinks, compile-time filtering, history and live
 * lines (non-terminal sinks).
 * @details Each scenario captures entries through a callback sink and prints
 * the observed results; tests/cases/log holds the expected values.
 */

/* Compile out one custom level in this file (scenario compile_mask). */
#define GENESIS_LOG_COMPILE_MASK	\
	(GENESIS_LOG_MASK_ALL & ~GENESIS_LOG_MASK(GENESIS_LOG_CUSTOM + 1))

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

	/* Internal */
#include "support/control.h"

	/* External */
#include "genesis/interface/format.h"
#include "genesis/interface/log.h"
#include "genesis/interface/log/live.h"

/* ----| Internals  |----- */

static char		g_out[4096];
static size_t	g_len;
static int		g_calls;
static int		g_side;

/** @brief Callback sink appending every entry to g_out. */
static void	capture(
	void				*context,
	t_genesis_log_level	level,
	const char			*entry,
	size_t				length
)
{
	(void)context;
	(void)level;
	g_calls++;
	if (length > sizeof(g_out) - 1 - g_len)
		length = sizeof(g_out) - 1 - g_len;
	memcpy(g_out + g_len, entry, length);
	g_len += length;
	g_out[g_len] = '\0';
}

/** @brief Callback sink that logs from inside itself. */
static void	recursive(
	void				*context,
	t_genesis_log_level	level,
	const char			*entry,
	size_t				length
)
{
	capture(context, level, entry, length);
	glog(GENESIS_LOG_INFO, "%s", "from the sink");
}

/** @brief Clear the captured output. */
static void	reset(void)
{
	g_len = 0;
	g_out[0] = '\0';
}

/** @brief Set the global layout and apply. */
static int	use_layout(
	const char	*format
)
{
	genesis_log_settings.format = format;
	return (genesis_log_settings.apply());
}

/** @brief Start a scenario: capture every level. */
static void	setup(void)
{
	reset();
	genesis_log_sink_callback(capture, NULL, GENESIS_LOG_MASK_ALL);
}

/**
 * @brief Elements in a custom order, custom levels, thread and location.
 */
static int	scenario_layout(
	int		argc,
	char	**argv
)
{
	char	expected[64];

	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	ctl_begin();
	ctl_status("apply", use_layout("%{LEVEL}|%{FUNC}|%{CODE}|%{TREE}%{MSG}%%"));
	ctl_status("log", glog_code(GENESIS_LOG_WARN, 7, "hello %d", 42));
	ctl_str("output", g_out);
	reset();
	genesis_log_settings.levels[GENESIS_LOG_CUSTOM] =
		(t_genesis_log_level_settings){"AUDIT", NULL, NULL};
	use_layout("%{LEVEL}");
	glog(GENESIS_LOG_CUSTOM, "%s", "x");
	glog(GENESIS_LOG_CUSTOM + 2, "%s", "x");
	ctl_str("custom", g_out);
	reset();
	use_layout("%{THREAD}|%{PID}");
	glog(GENESIS_LOG_INFO, "%s", "x");
	snprintf(expected, sizeof(expected), "%ld|%ld\n", (long)getpid(),
		(long)getpid());
	ctl_bool("main_thread_is_pid", !strcmp(g_out, expected));
	reset();
	use_layout("%{FILE}:%{LINE}");
	glog(GENESIS_LOG_INFO, "%s", "x");
	ctl_bool("location", strstr(g_out, "log.c:") != NULL);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief A level with its own layout, the others on the global one.
 */
static int	scenario_per_level(
	int		argc,
	char	**argv
)
{
	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	genesis_log_settings.levels[GENESIS_LOG_DEBUG].format = "D:%{MSG}";
	ctl_begin();
	ctl_status("apply", use_layout("%{LEVEL} %{MSG}"));
	glog(GENESIS_LOG_INFO, "%s", "a");
	glog(GENESIS_LOG_DEBUG, "%s", "b");
	ctl_str("output", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief Invalid layouts give EINVAL and keep the active configuration.
 */
static int	scenario_invalid(
	int		argc,
	char	**argv
)
{
	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	ctl_begin();
	ctl_status("valid", use_layout("ok %{MSG}"));
	ctl_status("unknown", use_layout("%{NOPE}"));
	ctl_status("option_refused", use_layout("%{LEVEL:x}"));
	ctl_status("errno_option", use_layout("%{ERRNO:foo}"));
	ctl_status("lone_percent", use_layout("50%"));
	ctl_status("bad_conversion", use_layout("%q"));
	ctl_status("unterminated", use_layout("%{MSG"));
	ctl_status("null", use_layout(NULL));
	ctl_status("bad_level", genesis_log(GENESIS_LOG_MAX_LEVEL, GENESIS_LOG_HERE, 0, "x"));
	ctl_status("null_format", genesis_log(GENESIS_LOG_INFO, GENESIS_LOG_HERE, 0, NULL));
	glog(GENESIS_LOG_INFO, "%s", "z");
	ctl_str("output", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief ERRNO options, glog_errno suffix and code, errno preserved.
 */
static int	scenario_errno(
	int		argc,
	char	**argv
)
{
	int	after;

	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	use_layout("%{ERRNO}|%{ERRNO:str}|%{ERRNO:string}|%{ERRNO:msg}|%{CODE}|%{MSG}");
	errno = ENOENT;
	glog(GENESIS_LOG_INFO, "%s", "x");
	glog_errno(GENESIS_LOG_ERROR, "open %s", "f");
	after = errno;
	ctl_begin();
	ctl_str("output", g_out);
	ctl_status("errno_after", after);
	reset();
	use_layout("%{ERRNO:str}");
	errno = 9999;
	glog(GENESIS_LOG_INFO, "%s", "x");
	ctl_str("unknown", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/** @brief Scope left by an early return. */
static void	inner(void)
{
	glog_scope(GENESIS_LOG_INFO, "%s", "inner");
	glog(GENESIS_LOG_INFO, "%s", "b");
	if (g_out[0])
		return ;
	glog(GENESIS_LOG_INFO, "%s", "unreached");
}

/**
 * @brief Nested scopes, callee nesting, return out of a scope, hidden scope.
 */
static int	scenario_scope(
	int		argc,
	char	**argv
)
{
	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	genesis_log_settings.display = GENESIS_LOG_MASK_ALL
		& ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
	use_layout("%{TREE}%{MSG}");
	{
		glog_scope(GENESIS_LOG_INFO, "%s", "outer");
		glog(GENESIS_LOG_INFO, "%s", "a");
		inner();
		glog(GENESIS_LOG_INFO, "%s", "c");
	}
	glog(GENESIS_LOG_INFO, "%s", "d");
	{
		glog_scope(GENESIS_LOG_DEBUG, "%s", "hidden");
		glog(GENESIS_LOG_INFO, "%s", "e");
	}
	ctl_begin();
	ctl_str("output", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief A timed scope logs its duration when it closes.
 */
static int	scenario_timed(
	int		argc,
	char	**argv
)
{
	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	use_layout("%{TREE}%{MSG}");
	{
		glog_scope_timed(GENESIS_LOG_INFO, "%s", "t");
		glog(GENESIS_LOG_INFO, "%s", "x");
	}
	ctl_begin();
	ctl_bool("header", !strncmp(g_out, "t\n|-- x\n`-- done in ",
		sizeof("t\n|-- x\n`-- done in ") - 1));
	ctl_bool("unit", g_len > 4 && !strcmp(g_out + g_len - 4, " ms\n"));
	genesis_log_close();
	ctl_end();
	return (0);
}

/** @brief Dump callback with nesting and a multi-line line. */
static void	dump_pair(
	t_genesis_log_writer	*writer,
	const void				*data
)
{
	genesis_log_wprint(writer, "k=%d", *(const int *)data);
	genesis_log_wpush(writer);
	genesis_log_wprint(writer, "%s", "nested\nlines");
	genesis_log_wpop(writer);
	genesis_log_wpop(writer);
	genesis_log_wprint(writer, "%s", "end");
}

/** @brief Dump callback failing on a NULL format. */
static void	dump_fail(
	t_genesis_log_writer	*writer,
	const void				*data
)
{
	(void)data;
	genesis_log_wprint(writer, NULL);
	genesis_log_wprint(writer, "%s", "ignored");
}

/**
 * @brief Continuation lines of messages and dumps, inside and outside scopes.
 */
static int	scenario_dump(
	int		argc,
	char	**argv
)
{
	const int	value = 1;

	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	use_layout("%{LEVEL} %{TREE}%{MSG}");
	ctl_begin();
	glog(GENESIS_LOG_INFO, "%s", "l1\nl2\n");
	ctl_str("multiline", g_out);
	reset();
	ctl_status("dump", glog_dump(GENESIS_LOG_INFO, dump_pair, &value, "title %s", "t"));
	ctl_str("output", g_out);
	reset();
	{
		glog_scope(GENESIS_LOG_INFO, "%s", "s");
		glog_dump(GENESIS_LOG_INFO, dump_pair, &value, "%s", "in");
	}
	ctl_str("in_scope", g_out);
	reset();
	ctl_status("writer_error", glog_dump(GENESIS_LOG_INFO, dump_fail, NULL, "%s", "x"));
	ctl_status("null_dump", genesis_log_dump(GENESIS_LOG_INFO, GENESIS_LOG_HERE,
		NULL, NULL, "x"));
	ctl_str("nothing", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief display and sink masks, fd sink, argument checks, recursion guard.
 */
static int	scenario_sinks(
	int		argc,
	char	**argv
)
{
	int		pipefd[2];
	char	pipe_out[128];
	ssize_t	size;

	(void)argv;
	if (argc != 0)
		return (2);
	ctl_begin();
	ctl_status("fd_invalid", genesis_log_sink_fd(-1, GENESIS_LOG_MASK_ALL));
	ctl_status("mask_empty", genesis_log_sink_fd(STDOUT_FILENO, 0));
	ctl_status("callback_null", genesis_log_sink_callback(NULL, NULL, 1));
	ctl_status("path_null", genesis_log_sink_path(NULL, 1));
	reset();
	genesis_log_sink_callback(capture, NULL, GENESIS_LOG_MASK(GENESIS_LOG_ERROR));
	ctl_status("pipe", pipe(pipefd));
	genesis_log_sink_fd(pipefd[1], GENESIS_LOG_MASK(GENESIS_LOG_INFO));
	genesis_log_settings.display = GENESIS_LOG_MASK_ALL
		& ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
	use_layout("%{COLOR}%{LEVEL}%{RESET} %{MSG}");
	ctl_status("filtered", glog(GENESIS_LOG_DEBUG, "%s", "debug"));
	glog(GENESIS_LOG_WARN, "%s", "no sink");
	glog(GENESIS_LOG_INFO, "%s", "to pipe");
	glog(GENESIS_LOG_ERROR, "%s", "to callback");
	close(pipefd[1]);
	size = read(pipefd[0], pipe_out, sizeof(pipe_out) - 1);
	pipe_out[size > 0 ? size : 0] = '\0';
	close(pipefd[0]);
	ctl_str("pipe_output", pipe_out);
	ctl_str("callback_output", g_out);
	genesis_log_close();
	reset();
	g_calls = 0;
	genesis_log_sink_callback(recursive, NULL, GENESIS_LOG_MASK_ALL);
	use_layout("%{MSG}");
	glog(GENESIS_LOG_INFO, "%s", "once");
	ctl_int("recursive_calls", g_calls);
	ctl_str("recursive_output", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief A path sink appends to a file and is closed by genesis_log_close().
 */
static int	scenario_path(
	int		argc,
	char	**argv
)
{
	char	path[] = "/tmp/genesis_log_XXXXXX";
	char	content[64];
	FILE	*file;
	size_t	size;
	int		fd;

	(void)argv;
	if (argc != 0)
		return (2);
	fd = mkstemp(path);
	if (fd < 0)
		return (1);
	close(fd);
	ctl_begin();
	ctl_status("sink", genesis_log_sink_path(path, GENESIS_LOG_MASK_ALL));
	use_layout("%{MSG}");
	glog(GENESIS_LOG_INFO, "%s", "a");
	glog(GENESIS_LOG_ERROR, "%s", "b");
	genesis_log_close();
	file = fopen(path, "r");
	size = file ? fread(content, 1, sizeof(content) - 1, file) : 0;
	content[size] = '\0';
	if (file)
		fclose(file);
	unlink(path);
	ctl_str("file", content);
	ctl_end();
	return (0);
}

/**
 * @brief Calls of a level outside GENESIS_LOG_COMPILE_MASK evaluate nothing.
 */
static int	scenario_compile_mask(
	int		argc,
	char	**argv
)
{
	int	status;

	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	use_layout("%{TREE}%{MSG}");
	status = glog(GENESIS_LOG_CUSTOM + 1, "%d", ++g_side);
	{
		glog_scope(GENESIS_LOG_CUSTOM + 1, "%d", ++g_side);
		glog(GENESIS_LOG_CUSTOM + 2, "%d", ++g_side);
	}
	ctl_begin();
	ctl_status("status", status);
	ctl_int("side_effects", g_side);
	ctl_str("output", g_out);
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief History: hidden levels recorded, ring overwrite, flush, flush_to,
 * clear, history_levels and capacity change.
 */
static int	scenario_history(
	int		argc,
	char	**argv
)
{
	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	ctl_begin();
	genesis_log_settings.history = 3;
	genesis_log_settings.display = GENESIS_LOG_MASK_ALL
		& ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
	ctl_status("apply", use_layout("%{LEVEL} %{TREE}%{MSG}"));
	glog(GENESIS_LOG_INFO, "%s", "a");
	{
		glog_scope(GENESIS_LOG_INFO, "%s", "s");
		glog(GENESIS_LOG_DEBUG, "%s", "b");
	}
	glog(GENESIS_LOG_DEBUG, "%s", "c");
	ctl_str("shown", g_out);
	reset();
	ctl_status("flush", genesis_log_history_flush());
	ctl_str("flushed", g_out);
	reset();
	genesis_log_history_flush();
	ctl_str("flushed_again", g_out);
	glog(GENESIS_LOG_DEBUG, "%s", "d");
	genesis_log_history_clear();
	genesis_log_history_flush();
	ctl_str("cleared", g_out);
	glog(GENESIS_LOG_DEBUG, "%s", "e");
	ctl_status("flush_to_null", genesis_log_history_flush_to(NULL, NULL));
	ctl_status("flush_to", genesis_log_history_flush_to(capture, NULL));
	ctl_str("flushed_to", g_out);
	reset();
	genesis_log_settings.history_levels = GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
	use_layout("%{LEVEL} %{MSG}");
	glog(GENESIS_LOG_INFO, "%s", "f");
	glog(GENESIS_LOG_DEBUG, "%s", "g");
	reset();
	genesis_log_history_flush();
	ctl_str("debug_only", g_out);
	reset();
	glog(GENESIS_LOG_DEBUG, "%s", "h");
	genesis_log_settings.history = 2;
	use_layout("%{LEVEL} %{MSG}");
	genesis_log_history_flush();
	ctl_str("resized", g_out);
	glog(GENESIS_LOG_DEBUG, "%s", "kept until close");
	genesis_log_close();
	ctl_end();
	return (0);
}

/**
 * @brief Live lines on non-terminal sinks: opening and final entries only.
 */
static int	scenario_live(
	int		argc,
	char	**argv
)
{
	t_genesis_log_live	*line;
	t_genesis_log_live	*other;

	(void)argv;
	if (argc != 0)
		return (2);
	setup();
	ctl_begin();
	genesis_log_settings.display = GENESIS_LOG_MASK_ALL
		& ~GENESIS_LOG_MASK(GENESIS_LOG_DEBUG);
	use_layout("%{LEVEL} %{TREE}%{MSG}");
	ctl_status("begin", glive(&line, GENESIS_LOG_INFO, "pull %d", 1));
	ctl_bool("handle", line != NULL);
	ctl_status("update", genesis_log_live_update(line, "%d%%", 50));
	glog(GENESIS_LOG_WARN, "%s", "between");
	ctl_status("end", genesis_log_live_end(line, "%s", "done"));
	glive(&other, GENESIS_LOG_ERROR, "%s", "w");
	genesis_log_live_update(other, "%s", "w2");
	ctl_status("end_last", genesis_log_live_end(other, NULL));
	ctl_str("output", g_out);
	reset();
	{
		glog_scope(GENESIS_LOG_INFO, "%s", "s");
		glive(&line, GENESIS_LOG_INFO, "%s", "in");
	}
	genesis_log_live_end(line, "%s", "out");
	ctl_str("depth", g_out);
	ctl_status("null_update", genesis_log_live_update(NULL, "%s", "x"));
	ctl_status("null_end", genesis_log_live_end(NULL, NULL));
	ctl_status("null_line", genesis_log_live_begin(NULL, GENESIS_LOG_INFO,
		GENESIS_LOG_HERE, "%s", "x"));
	ctl_status("bad_level", genesis_log_live_begin(&line, GENESIS_LOG_MAX_LEVEL,
		GENESIS_LOG_HERE, "%s", "x"));
	ctl_status("filtered", glive(&line, GENESIS_LOG_DEBUG, "%s", "x"));
	ctl_bool("filtered_null", line == NULL);
	g_side = 0;
	glive(&line, GENESIS_LOG_CUSTOM + 1, "%d", ++g_side);
	ctl_bool("compiled_out_null", line == NULL);
	ctl_int("compiled_out_side_effects", g_side);
	glive(&line, GENESIS_LOG_INFO, "%s", "open");
	ctl_status("null_format", genesis_log_live_update(line, NULL));
	genesis_log_close();
	ctl_end();
	return (0);
}

static const t_ctl_scenario	g_scenarios[] = {
	{"layout", scenario_layout},
	{"per_level", scenario_per_level},
	{"invalid", scenario_invalid},
	{"errno", scenario_errno},
	{"scope", scenario_scope},
	{"timed", scenario_timed},
	{"dump", scenario_dump},
	{"sinks", scenario_sinks},
	{"path", scenario_path},
	{"compile_mask", scenario_compile_mask},
	{"history", scenario_history},
	{"live", scenario_live},
	{NULL, NULL}
};

/* ----| Public     |----- */

int	main(
	int		argc,
	char	**argv
)
{
	const int	status = ctl_main(g_scenarios, argc, argv);

	// the format builtins registered by the first message stay allocated
	genesis_format_rm(GENESIS_FORMAT_BLTN_COLOR);
	genesis_format_rm(GENESIS_FORMAT_UUID);
	genesis_format_rm(GENESIS_FORMAT_JSON);
	genesis_format_rm(GENESIS_FORMAT_TOML);
	return (status);
}
