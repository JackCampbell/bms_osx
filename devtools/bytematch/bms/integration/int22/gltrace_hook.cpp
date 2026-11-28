// Test-only library for gltrace.py, loaded into a test game with lldb. It replaces every entry of
// ToGL's table (gGL) with a wrapper that reads glGetError before and after the real call, on
// whichever thread and context make it (render thread and shader preload worker), and prints each
// error. A flag left by a call that bypasses the table shows up as "before" the next traced call.
#include <atomic>
#include <dlfcn.h>
#include <malloc/malloc.h>
#include <stdio.h>
#include <string.h>
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>

static __thread bool in_begin;
static std::atomic<unsigned long> calls, errors;

static void check(const char *name, const char *when)
{
	for (int i = 0; i < 16; ++i) {
		const GLenum error = glGetError();
		if (error == GL_NO_ERROR)
			break;
		const unsigned long count = ++errors;
		if (count <= 400)
			fprintf(stderr, "R9_GLTRACE error %s %s 0x%x (error %lu, call %lu)\n", name, when, error, count,
				calls.load());
	}
}

struct Guard
{
	const char *name;
	explicit Guard(const char *n) : name(n)
	{
		if (!in_begin)
			check(name, "before");
	}
	~Guard()
	{
		if (!strcmp(name, "glBegin"))
			in_begin = true;
		else if (!strcmp(name, "glEnd"))
			in_begin = false;
		if (!in_begin)
			check(name, "after");
		const unsigned long count = ++calls;
		if (count % 500000 == 0)
			fprintf(stderr, "R9_GLTRACE calls %lu errors %lu\n", count, errors.load());
	}
};

template <class Tag, class F> struct Hook;
template <class Tag, class R, class... A> struct Hook<Tag, R (*)(A...)>
{
	static R (*real)(A...);
	static R call(A... a)
	{
		Guard guard(Tag::name());
		return real(a...);
	}
};
template <class Tag, class R, class... A> R (*Hook<Tag, R (*)(A...)>::real)(A...);

static int replaced;

template <class Tag, class F> static void hook(void **table, size_t entries)
{
	void *symbol = dlsym(RTLD_DEFAULT, Tag::name());
	if (!symbol || !strcmp(Tag::name(), "glGetError"))
		return;
	for (size_t i = 0; i < entries; ++i) {
		if (table[i] == symbol) {
			Hook<Tag, F>::real = (F)symbol;
			table[i] = (void *)&Hook<Tag, F>::call;
			++replaced;
		}
	}
}

extern "C" int r9_gltrace_install(void **table)
{
	const size_t entries = malloc_size(table) / sizeof(void *);
	unsigned pending = glGetError();
	fprintf(stderr, "R9_GLTRACE pending at install 0x%x\n", pending);
	for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i) {
	}
#define GL_EXT(x, major, minor)
#define HOOK(ret, fn, params)                                            \
	{                                                                    \
		struct Tag { static const char *name() { return #fn; } };        \
		hook<Tag, ret (*) params>(table, entries);                       \
	}
#define GL_FUNC(ext, req, ret, fn, params, args) HOOK(ret, fn, params)
#define GL_FUNC_VOID(ext, req, fn, params, args) HOOK(void, fn, params)
#include "togl/linuxwin/glfuncs.h"
	fprintf(stderr, "R9_GLTRACE installed %d entry points\n", replaced);
	return replaced;
}

__attribute__((destructor)) static void summary(void)
{
	fprintf(stderr, "R9_GLTRACE end calls %lu errors %lu\n", calls.load(), errors.load());
}
