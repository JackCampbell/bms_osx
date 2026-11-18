/*
 * LD_PRELOAD shim for running i386 srcds under qemu-user.
 *
 * At quit, CTextConsoleUnix::ShutDown (dedicated_srv.so) pthread_cancel()s
 * the stdin reader thread and joins it. Under qemu-user the cancellation's
 * forced unwind through the emulated signal frame faults in libgcc_s, so
 * every clean quit would end in SIGSEGV. Cancels issued from dedicated*.so
 * are recorded and dropped, and joins on those threads return at once; the
 * reader thread stays blocked in read() until exit() ends the process.
 * Every other pthread_cancel/pthread_join goes to libpthread unchanged.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#define MAX_SKIPPED 8
static pthread_t skipped[MAX_SKIPPED];
static int nskipped;

static int called_from_dedicated(void *ret)
{
	Dl_info info;
	return dladdr(ret, &info) && info.dli_fname && strstr(info.dli_fname, "/dedicated");
}

int pthread_cancel(pthread_t t)
{
	static int (*real)(pthread_t);
	if (!real)
		real = (int (*)(pthread_t))dlsym(RTLD_NEXT, "pthread_cancel");
	if (nskipped < MAX_SKIPPED && called_from_dedicated(__builtin_return_address(0))) {
		skipped[nskipped++] = t;
		fprintf(stderr, "SMOKE_SHIM: skipped pthread_cancel of console thread\n");
		return 0;
	}
	return real(t);
}

int pthread_join(pthread_t t, void **retval)
{
	static int (*real)(pthread_t, void **);
	int i;
	if (!real)
		real = (int (*)(pthread_t, void **))dlsym(RTLD_NEXT, "pthread_join");
	for (i = 0; i < nskipped; i++) {
		if (pthread_equal(skipped[i], t)) {
			if (retval)
				*retval = PTHREAD_CANCELED;
			return 0;
		}
	}
	return real(t, retval);
}
