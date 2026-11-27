// Test-only library for glcheck.py, loaded into a test game with lldb. A macOS shader warm-up
// draw in ToGL is glPushAttrib ... glFinish, glPopAttrib. These wrappers replace those three
// entry points in ToGL's table (gGL) and read glGetError around each of them.
#include <dlfcn.h>
#include <malloc/malloc.h>
#include <stdio.h>
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl.h>

static void (*real_push)(GLbitfield);
static void (*real_finish)(void);
static void (*real_pop)(void);
static unsigned draws, bad_draws, bad_pending, bad_restore;
static int inside;

// Reads every pending flag and returns the first one.
static unsigned drain(void)
{
	unsigned first = 0;
	for (int i = 0; i < 16; ++i) {
		GLenum error = glGetError();
		if (error == GL_NO_ERROR)
			break;
		if (!first)
			first = error;
	}
	return first;
}

static void hook_push(GLbitfield mask)
{
	unsigned error = drain();
	if (error)
		fprintf(stderr, "R9_GLCHECK pending 0x%x before warm-up draw %u (total %u)\n",
			error, draws + 1, ++bad_pending);
	inside = 1;
	real_push(mask);
}

static void hook_finish(void)
{
	real_finish();
	if (inside) {
		unsigned error = drain();
		++draws;
		if (error)
			++bad_draws;
		fprintf(stderr, "R9_GLCHECK draw %u error 0x%x bad %u\n", draws, error, bad_draws);
	}
}

static void hook_pop(void)
{
	real_pop();
	if (inside) {
		unsigned error = drain();
		if (error)
			fprintf(stderr, "R9_GLCHECK restore 0x%x after warm-up draw %u (total %u)\n",
				error, draws, ++bad_restore);
		inside = 0;
	}
}

int r9_glcheck_install(void **table)
{
	void *push = dlsym(RTLD_DEFAULT, "glPushAttrib");
	void *finish = dlsym(RTLD_DEFAULT, "glFinish");
	void *pop = dlsym(RTLD_DEFAULT, "glPopAttrib");
	int replaced = 0;
	real_push = (void (*)(GLbitfield))push;
	real_finish = (void (*)(void))finish;
	real_pop = (void (*)(void))pop;
	for (size_t i = 0; i < malloc_size(table) / sizeof(void *); ++i) {
		if (table[i] == push) {
			table[i] = (void *)hook_push;
			++replaced;
		} else if (table[i] == finish) {
			table[i] = (void *)hook_finish;
			++replaced;
		} else if (table[i] == pop) {
			table[i] = (void *)hook_pop;
			++replaced;
		}
	}
	fprintf(stderr, "R9_GLCHECK installed %d entry points\n", replaced);
	return replaced;
}
