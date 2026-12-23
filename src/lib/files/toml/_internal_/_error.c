/**
 * @file _edit.c
 * @brief Internal TOML tree mutation helpers.
*/
/* ----| Headers    |----- */
	/* Standard */
#include <string.h>
#include <errno.h>
#include <unistd.h>

	/* Internal */
#include "_toml.h"

	/* External */
#include "genesis/standards/formating.h"

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */

static inline int	_dump_tty(
	FILE *const					file,
	const t_toml_error *const	error
)
{
	int	r = 0;

	if (GENESIS_UNLIKELY(!error->errnum))
		return (fprintf(file, GENESIS_GREEN "Error: " GENESIS_RESET " Success\n"));

	if (error->errnum < 0)
	{
		if (error->str_line)
		{
			fprintf(file, GENESIS_GREEN "┌┤" GENESIS_RED "Error:" GENESIS_RESET " %s (%s:%d:%d)\n",
				strerror(-error->errnum), error->file ? error->file : "",
				error->line, error->col);


			fprintf(file, GENESIS_GREEN "│" GENESIS_RESET " %s", error->str_line);
			if (error->str_line[strlen(error->str_line) - 1] != '\n')
				fprintf(file, "\n");
			fprintf(file, GENESIS_GREEN "│%*s%s\n", error->col - 1, "", "─┬─");
			fprintf(file, "└");

			for (int i = 1; i < error->col; i++)
				fputs("─", file);
			fprintf(file, "─┘\n" GENESIS_RESET);
		}
		else
			fprintf(file, GENESIS_RED "Error:" GENESIS_RESET " %s (%s:%d:%d)\n",
				strerror(-error->errnum), error->file ? error->file : "",
				error->line, error->col);
	}
	else
	{
		if (error->str_line)
		{
			fprintf(file, GENESIS_GREEN "┌┤" GENESIS_RED "Error:" GENESIS_RESET " %s (%s:%d:%d)\n",
				_toml_error_str(error->errnum), error->file ? error->file : "",
				error->line, error->col);


			fprintf(file, GENESIS_GREEN "│" GENESIS_RESET " %s", error->str_line);
			if (error->str_line[strlen(error->str_line) - 1] != '\n')
				fprintf(file, "\n");
			fprintf(file, GENESIS_GREEN "│%*s%s\n", error->col - 1, "", "─┬─");
			fprintf(file, "└");

			for (int i = 1; i < error->col; i++)
				fputs("─", file);
			fprintf(file, "─┘\n" GENESIS_RESET);
		}
		else
			fprintf(file, GENESIS_RED "Error:" GENESIS_RESET " %s (%s:%d:%d)\n",
				_toml_error_str(error->errnum), error->file ? error->file : "",
				error->line, error->col);
	}

	return (r);
}

static inline int	_dump(
	FILE *const					file,
	const t_toml_error *const	error
)
{
	int	r = 0;

	if (GENESIS_UNLIKELY(!error->errnum))
		return (fprintf(file, "Error: Success\n"));

	if (error->errnum < 0)
	{
		if (error->str_line)
		{
			fprintf(file, "┌┤Error: %s (%s:%d:%d)\n",
				strerror(-error->errnum), error->file ? error->file : "",
				error->line, error->col);


			fprintf(file, "│ %s", error->str_line);
			if (error->str_line[strlen(error->str_line) - 1] != '\n')
				fprintf(file, "\n");
			fprintf(file, "│%*s%s\n", error->col - 1, "", "─┬─");
			fprintf(file, "└");

			for (int i = 1; i < error->col; i++)
				fputs("─", file);
			fprintf(file, "─┘\n");
		}
		else
			fprintf(file, "Error: %s (%s:%d:%d)\n",
				strerror(-error->errnum), error->file ? error->file : "",
				error->line, error->col);
	}
	else
	{
		if (error->str_line)
		{
			fprintf(file, "┌┤Error: %s (%s:%d:%d)\n",
				_toml_error_str(error->errnum), error->file ? error->file : "",
				error->line, error->col);


			fprintf(file, "│ %s", error->str_line);
			if (error->str_line[strlen(error->str_line) - 1] != '\n')
				fprintf(file, "\n");
			fprintf(file, "│%*s%s\n", error->col - 1, "", "─┬─");
			fprintf(file, "└");

			for (int i = 1; i < error->col; i++)
				fputs("─", file);
			fprintf(file, "─┘\n");
		}
		else
			fprintf(file, "Error: %s (%s:%d:%d)\n",
				_toml_error_str(error->errnum), error->file ? error->file : "",
				error->line, error->col);
	}

	return (r);
}

/* ----| Public     |----- */

__attribute__((destructor))
void	_toml_error_free(void)
{
	t_toml_error *const	error = _toml_error();

	setting->free(error->str_line);
	setting->free(error->file);
	error->str_line = NULL;
	error->file = NULL;
}

t_toml_error	*_toml_error(void)
{
	static t_toml_error	error = {0};

	return (&error);
}

int	_toml_error_set(
	const char *const	line_str,
	const char *const	file,
	const int			line,
	const int			col,
	const int			errnum
)
{
	t_toml_error *const	error = _toml_error();
	char				*str = NULL;
	char				*_file = NULL;

	if (line_str)
	{
		str = setting->dup(line_str, strlen(line_str) + 1);

		if (GENESIS_UNLIKELY(!str))
		{
			_toml_error_set(NULL, file, line, col, -errno);
			return (-errno);
		}
	}

	if (file)
	{
		_file = setting->dup(file, strlen(file) + 1);

		if (GENESIS_UNLIKELY(!_file))
		{
			setting->free(str);
			_toml_error_set(NULL, NULL, line, col, -errno);
			return (-errno);
		}
	}

	// freed only now: `file` may alias the previous error's file
	setting->free(error->str_line);
	setting->free(error->file);
	*error = (t_toml_error){
		.str_line = str,
		.file = _file,
		.line = line,
		.col = col,
		.errnum = errnum
	};

	return (error_none);
}

const char	*_toml_error_str(
	const enum e_toml_errors	errnum
)
{
	static const char	*strs[] = {
		[TOML_ERROR_NONE]						= "Success",
		[TOML_ERROR_INVALID_ARG]				= "Invalid argument",
		[TOML_ERROR_INVALID_FILE]				= "Invalid file",
		[TOML_ERROR_NOT_IMPLEMENTED]			= "Not implemented",
		[TOML_ERROR_SYSCALL_FAIL]				= "System call failed",
		[TOML_ERROR_CONNECTION_FAIL]			= "Connection failed",
		[TOML_ERROR_PARSE]						= "TOML parsing failed",
		[TOML_ERROR_UNEXPECTED_EOF]				= "Unexpected end of TOML input",
		[TOML_ERROR_UNEXPECTED_TOKEN]			= "Unexpected TOML token",
		[TOML_ERROR_INVALID_KEY]				= "Invalid TOML key",
		[TOML_ERROR_EMPTY_KEY]					= "Empty TOML key",
		[TOML_ERROR_INVALID_PATH]				= "Invalid TOML path",
		[TOML_ERROR_PATH_CONFLICT]				= "TOML path conflicts with an existing value",
		[TOML_ERROR_INVALID_TABLE]				= "Invalid TOML table",
		[TOML_ERROR_DUPLICATE_TABLE]			= "Duplicate TOML table",
		[TOML_ERROR_DUPLICATE_KEY]				= "Duplicate TOML key",
		[TOML_ERROR_INVALID_VALUE]				= "Invalid TOML value",
		[TOML_ERROR_INVALID_STRING]				= "Invalid TOML string",
		[TOML_ERROR_UNTERMINATED_STRING]		= "Unterminated TOML string",
		[TOML_ERROR_INVALID_ESCAPE]				= "Invalid TOML escape sequence",
		[TOML_ERROR_INVALID_INTEGER]			= "Invalid TOML integer",
		[TOML_ERROR_INVALID_FLOAT]				= "Invalid TOML float",
		[TOML_ERROR_INVALID_BOOL]				= "Invalid TOML boolean",
		[TOML_ERROR_INVALID_DATETIME]			= "Invalid TOML date/time",
		[TOML_ERROR_INVALID_ARRAY]				= "Invalid TOML array",
		[TOML_ERROR_UNTERMINATED_ARRAY]			= "Unterminated TOML array",
		[TOML_ERROR_INVALID_INLINE_TABLE] 		= "Invalid TOML inline table",
		[TOML_ERROR_UNTERMINATED_INLINE_TABLE]	= "Unterminated TOML inline table",
		[TOML_ERROR_INVALID_TYPE]				= "Invalid TOML type",
		[TOML_ERROR_TYPE_MISMATCH]				= "TOML type mismatch",
		[TOML_ERROR_INDEX_OUT_OF_RANGE]			= "TOML array index out of range"
	};
	static char			fallback[32] = {0};

	if (GENESIS_UNLIKELY(errnum < 0 || errnum >= TOML_ERROR_COUNT || !strs[errnum]))
	{
		snprintf(fallback, sizeof(fallback), "Unknown error (%d)", errnum);
		return (fallback);
	}

	return (strs[errnum]);
}

void	_toml_perror(
	const char *const s
)
{
	char	format[4096] = {0};

	snprintf(format, sizeof(format), "%s: %%s\n", s);
	fprintf(stderr, format, _toml_error_str(_toml_error()->errnum));
}

void	_toml_error_dump(
	FILE *const file
)
{
	const t_toml_error *const	error = _toml_error();

	if (isatty(fileno(file)))
		_dump_tty(file, error);
	else
		_dump(file, error);
}
