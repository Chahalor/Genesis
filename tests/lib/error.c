#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <errno.h>
#include <limits.h>
#include "lib/error.h"

static int	g_last_code;

static const char	*fake_describe(
	int	code
)
{
	g_last_code = code;
	return ("fake message");
}

static const t_genesis_error_module	g_fake_module = {
	.name		= "test.fake",
	.describe	= fake_describe
};

static void	test_valid_module_forwards_code(void **state)
{
	const int	codes[] = {0, EINVAL, -1, INT_MIN, INT_MAX};
	size_t		i;

	(void)state;
	for (i = 0; i < sizeof(codes) / sizeof(codes[0]); i++)
	{
		g_last_code = 12345;
		assert_string_equal(genesis_strerror(&g_fake_module, codes[i]),
			"fake message");
		assert_int_equal(g_last_code, codes[i]);
	}
}

static void	test_null_module(void **state)
{
	(void)state;
	assert_string_equal(genesis_strerror(NULL, EINVAL),
		"Unknown Genesis module");
	assert_string_equal(genesis_strerror(NULL, 0),
		"Unknown Genesis module");
}

static void	test_incomplete_module(void **state)
{
	const t_genesis_error_module	no_name = {
		.name = NULL, .describe = fake_describe};
	const t_genesis_error_module	no_describe = {
		.name = "test.empty", .describe = NULL};

	(void)state;
	g_last_code = 12345;
	assert_string_equal(genesis_strerror(&no_name, -1),
		"Unknown Genesis module");
	assert_int_equal(g_last_code, 12345);
	assert_string_equal(genesis_strerror(&no_describe, -1),
		"Unknown Genesis module");
}

int	main(void)
{
	const struct CMUnitTest	tests[] = {
		cmocka_unit_test(test_valid_module_forwards_code),
		cmocka_unit_test(test_null_module),
		cmocka_unit_test(test_incomplete_module)
	};

	return (cmocka_run_group_tests(tests, NULL, NULL));
}
