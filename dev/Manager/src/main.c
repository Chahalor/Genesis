/**
 * 
*/
/* ----| Headers    |----- */
	/* Standard */
#include <errno.h>
#include <string.h>
#include <stdlib.h>

	/* Internal */
#include "types.h"
#include "manager.h"

	/* External */
#include "genesis/files/toml.h"
#include "genesis/interface/args.h"

/* ----| Prototypes |----- */
	//...

/* ----| Internals  |----- */
	//...

/* ----| Public     |----- */

int main(int argc, char const *argv[])
{
	int				exit_status = EXIT_SUCCESS;
	Config			config = {0};
	t_args_parser	*parser = setup_args();
	t_args_output	*output = NULL;
	int				err = 0;

	if (GENESIS_UNLIKELY(!parser))
	{
		perror("parser setup");
		return (errno);
	}

	output = args_parse(parser, argc, argv);
	if (GENESIS_UNLIKELY(!output))
	{
		perror("args parsing");
		return (errno);
	}

	if (GENESIS_UNLIKELY(args_error(output)))
	{
		fprintf(stderr, "invalid args during parsing: %s\n", args_error_str(args_error(output)));
		return (EINVAL);
	}

	if (GENESIS_UNLIKELY(arsg_extract(output, &config)))
	{
		fprintf(stderr, "invalid args found\n");
		args_show_help(parser, EINVAL);
	}
	else if (config.cli.help)
		args_show_help(parser, EXIT_SUCCESS);

	switch (config.sub.name)
	{
	case INIT:
	{
		exit_status = init_all(&config);
		break;
	}
	case SETUP:
	{
		err = setup_setup(&config, output);
		if (GENESIS_UNLIKELY(err))
			return (err);

		err = config_load(&config, config.consts.path_config_file, config.cli.init);
		if (GENESIS_UNLIKELY(err))
			return (err);

		err = modules_load(&config, config.consts.path_modules_file);
		if (GENESIS_UNLIKELY(err))
			return (err);

		exit_status = setup(&config);
		break;
	}
	case UPDATE:
		fprintf(stderr, "Not implemented yet\n");
		exit_status = ENOSYS;
		break;
	case LIST:
	{
		err = config_load(&config, config.consts.path_config_file, false);
		if (GENESIS_UNLIKELY(err))
			return (err);

		err = modules_load(&config, config.consts.path_modules_file);
		if (GENESIS_UNLIKELY(err))
			return (err);

		exit_status = list(&config);
		break;
	}
	default:
		fprintf(stderr, "default way, look like the wrong sub command has been used\n");	//rm
		args_show_help(parser, EINVAL);
		break;
	}

	args_parser_free(parser);
	args_output_free(output);
	return (exit_status);
}
