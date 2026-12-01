#include <stdarg.h>
#include <stddef.h>
#include <setjmp.h>
#include <cmocka.h>
#include <errno.h>
#include <string.h>
#include "core/buffer/error.h"

static void test_buffer_strerror(void **state)
{
	(void)state;
	assert_string_equal(core_buffer_strerror(0), "Success");
	assert_string_equal(core_buffer_strerror(EINVAL), strerror(EINVAL));
	assert_string_equal(
		core_buffer_strerror(-BUFFER_ERROR_SOURCE_OUT_OF_RANGE),
		"Source range is outside the buffer contents");
	assert_string_equal(core_buffer_strerror(-1000),
		"Unknown buffer error");
}

static void test_buffer_descriptor(void **state)
{
	(void)state;
	assert_string_equal(genesis_buffer_error_module.name, "core.buffer");
	assert_ptr_equal(genesis_buffer_error_module.describe,
		core_buffer_strerror);
}

int main(void)
{
	const struct CMUnitTest tests[] = {
		cmocka_unit_test(test_buffer_strerror),
		cmocka_unit_test(test_buffer_descriptor)
	};

	return (cmocka_run_group_tests(tests, NULL, NULL));
}
