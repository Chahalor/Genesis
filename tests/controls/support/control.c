/**
 * @file control.c
 * @brief Scenario dispatch and JSON writer for Genesis control programs.
 */

/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <stdio.h>
#include <string.h>

	/* Internal */
#include "control.h"

/* ----| Internals  |----- */

#define CTL_MAX_DEPTH	32

/** @brief Whether the current container already holds a value. */
static int	g_has_value[CTL_MAX_DEPTH];
static int	g_depth = 0;

static void	ctl_key(
	const char	*key
)
{
	if (g_has_value[g_depth])
		putchar(',');
	g_has_value[g_depth] = 1;
	if (key)
		printf("\"%s\":", key);
}

static void	ctl_open(
	const char	*key,
	char		bracket
)
{
	ctl_key(key);
	putchar(bracket);
	if (g_depth + 1 < CTL_MAX_DEPTH)
		g_depth++;
	g_has_value[g_depth] = 0;
}

static void	ctl_close(
	char	bracket
)
{
	putchar(bracket);
	if (g_depth > 0)
		g_depth--;
}

static void	ctl_escaped(
	const char	*bytes,
	size_t		length
)
{
	size_t			i;
	unsigned char	c;

	putchar('"');
	for (i = 0; i < length; i++)
	{
		c = (unsigned char)bytes[i];
		if (c == '"' || c == '\\')
			printf("\\%c", c);
		else if (c == '\n')
			fputs("\\n", stdout);
		else if (c == '\t')
			fputs("\\t", stdout);
		else if (c < 0x20 || c == 0x7f)
			printf("\\u%04x", c);
		else
			putchar(c);
	}
	putchar('"');
}

static const char	*ctl_errno_name(
	int	code
)
{
	static const struct
	{
		int			code;
		const char	*name;
	}	names[] = {
		{EINVAL, "EINVAL"}, {ENOMEM, "ENOMEM"}, {ENOSPC, "ENOSPC"},
		{EOVERFLOW, "EOVERFLOW"}, {ERANGE, "ERANGE"}, {ENOENT, "ENOENT"},
		{EEXIST, "EEXIST"}, {EBADF, "EBADF"}, {EIO, "EIO"},
		{EACCES, "EACCES"}, {ENOTSUP, "ENOTSUP"}, {EAGAIN, "EAGAIN"},
		{EPERM, "EPERM"}, {EBUSY, "EBUSY"}, {E2BIG, "E2BIG"},
		{EDOM, "EDOM"}
	};
	size_t	i;

	for (i = 0; i < sizeof(names) / sizeof(names[0]); i++)
		if (names[i].code == code)
			return (names[i].name);
	return (NULL);
}

/* ----| Public     |----- */

int	ctl_main(
	const t_ctl_scenario	*table,
	int						argc,
	char					**argv
)
{
	size_t	i;

	if (argc < 2)
	{
		fprintf(stderr, "usage: %s <scenario> [args...] | --list\n", argv[0]);
		return (2);
	}
	for (i = 0; table[i].name; i++)
	{
		if (strcmp(argv[1], "--list") == 0)
			puts(table[i].name);
		else if (strcmp(argv[1], table[i].name) == 0)
			return (table[i].run(argc - 2, argv + 2));
	}
	if (strcmp(argv[1], "--list") == 0)
		return (0);
	fprintf(stderr, "%s: unknown scenario '%s'\n", argv[0], argv[1]);
	return (2);
}

void	ctl_begin(void)
{
	g_depth = 0;
	g_has_value[0] = 0;
	putchar('{');
	g_depth = 1;
	g_has_value[1] = 0;
}

void	ctl_end(void)
{
	puts("}");
	g_depth = 0;
	fflush(stdout);
}

void	ctl_object(
	const char	*key
)
{
	ctl_open(key, '{');
}

void	ctl_object_end(void)
{
	ctl_close('}');
}

void	ctl_array(
	const char	*key
)
{
	ctl_open(key, '[');
}

void	ctl_array_end(void)
{
	ctl_close(']');
}

void	ctl_int(
	const char	*key,
	long long	value
)
{
	ctl_key(key);
	printf("%lld", value);
}

void	ctl_uint(
	const char			*key,
	unsigned long long	value
)
{
	ctl_key(key);
	printf("%llu", value);
}

void	ctl_bool(
	const char	*key,
	int			value
)
{
	ctl_key(key);
	fputs(value ? "true" : "false", stdout);
}

void	ctl_null(
	const char	*key
)
{
	ctl_key(key);
	fputs("null", stdout);
}

void	ctl_str(
	const char	*key,
	const char	*value
)
{
	if (!value)
	{
		ctl_null(key);
		return ;
	}
	ctl_key(key);
	ctl_escaped(value, strlen(value));
}

void	ctl_mem(
	const char	*key,
	const void	*bytes,
	size_t		length
)
{
	if (!bytes)
	{
		ctl_null(key);
		return ;
	}
	ctl_key(key);
	ctl_escaped(bytes, length);
}

void	ctl_status(
	const char	*key,
	int			code
)
{
	const char	*name;

	if (code == 0)
	{
		ctl_str(key, "OK");
		return ;
	}
	if (code < 0)
	{
		ctl_int(key, code);
		return ;
	}
	name = ctl_errno_name(code);
	if (name)
	{
		ctl_str(key, name);
		return ;
	}
	ctl_key(key);
	printf("\"errno:%d\"", code);
}
