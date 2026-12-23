/**
 * @file _thread.c
 * @brief Kernel thread id for `%{THREAD}`.
 * @details Alone in its file: _GNU_SOURCE would switch strerror_r() to its
 * GNU form in the rendering code. Not cached, so it stays right after fork().
 */

#define _GNU_SOURCE

/* ----| Headers    |----- */
	/* Standard */
#include <unistd.h>
#include <sys/syscall.h>

	/* Internal */
#include "_log.h"

/* ----| Public     |----- */

long	_log_thread_id(void)
{
#ifdef SYS_gettid
	return (syscall(SYS_gettid));
#else
	return ((long)getpid());
#endif
}
