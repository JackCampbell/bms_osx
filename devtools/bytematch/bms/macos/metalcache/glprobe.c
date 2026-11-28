// Lane bms-r11-metalcache: an offscreen legacy OpenGL 2.1 program (no window, no focus, no input) that
// does what ToGL does at a first draw: link a GLSL 1.20 pair, then draw it with a few fixed-function
// state variants, and times each first draw with glFinish. Apple's GL on Metal builds its Metal
// pipelines at that draw, so the times show the driver's compile cost and whether Apple's per-app
// Metal cache (DARWIN_USER_CACHE_DIR/<bundle id>/com.apple.metal) makes a second launch cheaper.
//
//   usage: glprobe <programs> <seed> [variants]
// <programs> distinct shader pairs (generated from <seed>, so the same seed gives the same sources),
// [variants] state variants per pair (default 4): 0 opaque, 1 alpha blend, 2 additive blend with no
// depth write, 3 a different vertex layout (stride 48 instead of 32). Output lines:
//   PROBE link <i> <ms>            glLinkProgram + GL_LINK_STATUS
//   PROBE draw <i> <variant> <ms>  first glDrawArrays of that state + glFinish
//   PROBE again <i> <ms>           a repeat of variant 0 (should be cheap: the pipeline exists)
//   PROBE total ...
// Build: clang -O2 -o glprobe glprobe.c -framework OpenGL -sectcreate __TEXT __info_plist probe.plist
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

static unsigned rng;
static float frand(void)
{
	rng = rng * 1664525u + 1013904223u;
	return (rng >> 8) / 16777216.0f;
}

// A ToGL-sized fragment shader: four samplers, a few dozen uniform registers and ~120 ALU lines.
static char *make_fs(int index)
{
	size_t cap = 64 * 1024, len = 0;
	char *s = malloc(cap);
	len += snprintf(s + len, cap - len,
		"#version 120\nuniform vec4 pc[32];\nuniform sampler2D s0, s1, s2, s3;\n"
		"varying vec4 t0, t1, c0;\nvoid main() {\n"
		" vec4 r0 = texture2D(s0, t0.xy), r1 = texture2D(s1, t0.zw), r2 = texture2D(s2, t1.xy);\n"
		" vec4 r3 = texture2D(s3, t1.zw), r4 = c0;\n");
	int lines = 90 + (index % 7) * 10;
	for (int i = 0; i < lines; i++) {
		int a = (int)(frand() * 5), b = (int)(frand() * 5), d = (int)(frand() * 5), k = (int)(frand() * 32);
		float f = frand() * 2.0f - 1.0f;
		switch ((int)(frand() * 6)) {
		case 0: len += snprintf(s + len, cap - len, " r%d = r%d * r%d + pc[%d] * %.5f;\n", d, a, b, k, f); break;
		case 1: len += snprintf(s + len, cap - len, " r%d = vec4(dot(r%d.xyz, r%d.xyz) + %.5f);\n", d, a, b, f); break;
		case 2: len += snprintf(s + len, cap - len, " r%d = clamp(r%d - r%d * %.5f, 0.0, 1.0);\n", d, a, b, f); break;
		case 3: len += snprintf(s + len, cap - len, " r%d = mix(r%d, r%d, pc[%d].x);\n", d, a, b, k); break;
		case 4: len += snprintf(s + len, cap - len, " r%d = r%d.yzwx * max(r%d, vec4(%.5f));\n", d, a, b, f); break;
		default: len += snprintf(s + len, cap - len, " r%d = exp2(r%d * %.5f) * inversesqrt(abs(r%d) + 0.001);\n", d, a, f, b); break;
		}
	}
	len += snprintf(s + len, cap - len, " gl_FragColor = r0 + r1 * 0.5 + r2 * 0.25 + r3 * 0.125 + r4 * %.5f;\n}\n", frand());
	return s;
}

static char *make_vs(int index)
{
	size_t cap = 16 * 1024, len = 0;
	char *s = malloc(cap);
	len += snprintf(s + len, cap - len,
		"#version 120\nuniform vec4 vc[64];\nattribute vec4 v0, v1, v2;\nvarying vec4 t0, t1, c0;\n"
		"void main() {\n vec4 p = vec4(v0.xyz, 1.0);\n"
		" gl_Position = vec4(dot(p, vc[0]), dot(p, vc[1]), dot(p, vc[2]), dot(p, vc[3]));\n");
	for (int i = 0; i < 6 + index % 5; i++)
		len += snprintf(s + len, cap - len, " p = p * %.5f + vc[%d];\n", frand(), 4 + (int)(frand() * 60));
	len += snprintf(s + len, cap - len, " t0 = v1 + p * 0.001; t1 = v2 * %.5f; c0 = p;\n}\n", frand());
	return s;
}

static GLuint compile(GLenum kind, const char *src)
{
	GLuint s = glCreateShader(kind);
	glShaderSource(s, 1, &src, NULL);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[4096];
		glGetShaderInfoLog(s, sizeof log, NULL, log);
		fprintf(stderr, "compile failed: %s\n", log);
		exit(2);
	}
	return s;
}

static float verts[3 * 12];

static void set_layout(GLuint prog, int stride_floats)
{
	static float buf[3 * 12 * 2];
	const char *names[3] = { "v0", "v1", "v2" };
	for (int v = 0; v < 3; v++)
		for (int f = 0; f < stride_floats; f++)
			buf[v * stride_floats + f] = f < 12 ? verts[v * 12 + f] : 0.0f;
	for (int a = 0; a < 3; a++) {
		GLint loc = glGetAttribLocation(prog, names[a]);
		if (loc < 0)
			continue;
		glEnableVertexAttribArray(loc);
		glVertexAttribPointer(loc, 4, GL_FLOAT, GL_FALSE, stride_floats * 4, buf + a * 4);
	}
}

int main(int argc, char **argv)
{
	if (argc < 3) {
		fprintf(stderr, "usage: glprobe <programs> <seed> [variants]\n");
		return 1;
	}
	int programs = atoi(argv[1]), variants = argc > 3 ? atoi(argv[3]) : 4;
	unsigned seed = (unsigned)strtoul(argv[2], NULL, 0);
	CGLPixelFormatAttribute attrs[] = { kCGLPFAAccelerated, kCGLPFAOpenGLProfile,
		(CGLPixelFormatAttribute)kCGLOGLPVersion_Legacy, kCGLPFAColorSize, 24, kCGLPFAAlphaSize, 8,
		kCGLPFADepthSize, 24, (CGLPixelFormatAttribute)0 };
	CGLPixelFormatObj pf;
	GLint npf;
	CGLContextObj ctx;
	if (CGLChoosePixelFormat(attrs, &pf, &npf) || !pf || CGLCreateContext(pf, NULL, &ctx)) {
		fprintf(stderr, "no CGL context\n");
		return 1;
	}
	CGLSetCurrentContext(ctx);
	printf("PROBE renderer %s | %s\n", glGetString(GL_RENDERER), glGetString(GL_VERSION));
	GLuint fbo, color, depth;
	glGenFramebuffersEXT(1, &fbo);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
	glGenRenderbuffersEXT(1, &color);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, color);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_RGBA8, 64, 64);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT, color);
	glGenRenderbuffersEXT(1, &depth);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, depth);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, 64, 64);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, depth);
	glViewport(0, 0, 64, 64);
	GLuint tex[4];
	glGenTextures(4, tex);
	unsigned char pixels[16 * 16 * 4];
	for (int i = 0; i < (int)sizeof pixels; i++)
		pixels[i] = (unsigned char)(i * 37);
	for (int t = 0; t < 4; t++) {
		glActiveTexture(GL_TEXTURE0 + t);
		glBindTexture(GL_TEXTURE_2D, tex[t]);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
	}
	float tri[3][4] = { { -1, -1, 0.5f, 1 }, { 3, -1, 0.5f, 1 }, { -1, 3, 0.5f, 1 } };
	for (int v = 0; v < 3; v++)
		for (int f = 0; f < 12; f++)
			verts[v * 12 + f] = f < 4 ? tri[v][f] : 0.25f * f;
	glEnable(GL_DEPTH_TEST);
	glFinish();
	double t_link = 0, t_draw = 0, t_again = 0, started = now_ms();
	for (int i = 0; i < programs; i++) {
		rng = seed * 2654435761u + (unsigned)i * 40503u;
		char *vs = make_vs(i), *fs = make_fs(i);
		double t0 = now_ms();
		GLuint p = glCreateProgram();
		glAttachShader(p, compile(GL_VERTEX_SHADER, vs));
		glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
		glLinkProgram(p);
		GLint ok = 0;
		glGetProgramiv(p, GL_LINK_STATUS, &ok);
		double t1 = now_ms();
		if (!ok) {
			fprintf(stderr, "link failed %d\n", i);
			return 2;
		}
		printf("PROBE link %d %.3f\n", i, t1 - t0);
		t_link += t1 - t0;
		glUseProgram(p);
		char name[8];
		for (int t = 0; t < 4; t++) {
			snprintf(name, sizeof name, "s%d", t);
			glUniform1i(glGetUniformLocation(p, name), t);
		}
		float consts[64 * 4];
		for (int c = 0; c < 64 * 4; c++)
			consts[c] = (c % 5 == 0) ? 1.0f : 0.01f;
		glUniform4fv(glGetUniformLocation(p, "vc"), 64, consts);
		glUniform4fv(glGetUniformLocation(p, "pc"), 32, consts);
		for (int v = 0; v < variants; v++) {
			glDisable(GL_BLEND);
			glDepthMask(GL_TRUE);
			if (v == 1) {
				glEnable(GL_BLEND);
				glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			} else if (v == 2) {
				glEnable(GL_BLEND);
				glBlendFunc(GL_ONE, GL_ONE);
				glDepthMask(GL_FALSE);
			}
			set_layout(p, v == 3 ? 12 : 8);
			double d0 = now_ms();
			glDrawArrays(GL_TRIANGLES, 0, 3);
			glFinish();
			double d1 = now_ms();
			printf("PROBE draw %d %d %.3f\n", i, v, d1 - d0);
			t_draw += d1 - d0;
		}
		glDisable(GL_BLEND);
		glDepthMask(GL_TRUE);
		set_layout(p, 8);
		double a0 = now_ms();
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glFinish();
		double a1 = now_ms();
		printf("PROBE again %d %.3f\n", i, a1 - a0);
		t_again += a1 - a0;
		free(vs);
		free(fs);
	}
	printf("PROBE total programs %d variants %d link %.1f ms first-draws %.1f ms repeats %.1f ms wall %.1f ms\n",
	       programs, variants, t_link, t_draw, t_again, now_ms() - started);
	fflush(stdout);
	CGLSetCurrentContext(NULL);
	CGLDestroyContext(ctx);
	return 0;
}
