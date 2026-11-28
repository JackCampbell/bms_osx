// Lane bms-r11-warmvariants: which texture properties change Apple's fragment pluginData (and so the Metal
// pipeline). Offscreen CGL legacy 2.1 context, one GLSL 1.20 program with a sampler2DShadow on unit 0 and a
// sampler2D on unit 1; each case binds different textures and draws once. Run with libmtlspy and
// MTLSPY_PROPS=2: the props line after each "CASE" line holds ff.pluginData.hex.
// Build: clang -O2 -o texprobe texprobe.c -framework OpenGL -sectcreate __TEXT __info_plist texprobe.plist
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <stdio.h>
#include <string.h>

static GLuint make_tex(GLenum fmt, int compare, GLenum filter, GLenum wrap, int border)
{
	GLuint t;
	glGenTextures(1, &t);
	glBindTexture(GL_TEXTURE_2D, t);
	if (fmt == GL_DEPTH24_STENCIL8_EXT)
		glTexImage2D(GL_TEXTURE_2D, 0, fmt, 4, 4, 0, GL_DEPTH_STENCIL_EXT, GL_UNSIGNED_INT_24_8_EXT, NULL);
	else if (fmt == GL_DEPTH_COMPONENT24)
		glTexImage2D(GL_TEXTURE_2D, 0, fmt, 4, 4, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
	else
		glTexImage2D(GL_TEXTURE_2D, 0, fmt, 4, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
	if (border) {
		float c[4] = { 1, 1, 1, 1 };
		glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, c);
	}
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, compare ? GL_COMPARE_R_TO_TEXTURE : GL_NONE);
	if (compare)
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	return t;
}

static GLuint make_other(GLenum target, GLenum fmt, GLenum type, int size)
{
	GLuint t;
	glGenTextures(1, &t);
	glBindTexture(target, t);
	glTexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	if (target == GL_TEXTURE_CUBE_MAP)
		for (int f = 0; f < 6; f++)
			glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, fmt, size, size, 0, GL_RGBA, type, NULL);
	else if (target == GL_TEXTURE_3D)
		glTexImage3D(target, 0, fmt, size, size, size, 0, GL_RGBA, type, NULL);
	else
		glTexImage2D(target, 0, fmt, size, size, 0, GL_RGBA, type, NULL);
	return t;
}

int main(void)
{
	CGLPixelFormatAttribute attrs[] = { kCGLPFAAccelerated, kCGLPFAOpenGLProfile,
		(CGLPixelFormatAttribute)kCGLOGLPVersion_Legacy, kCGLPFAColorSize, 24, kCGLPFAAlphaSize, 8,
		(CGLPixelFormatAttribute)0 };
	CGLPixelFormatObj pf;
	GLint npf;
	CGLContextObj ctx;
	if (CGLChoosePixelFormat(attrs, &pf, &npf) || !pf || CGLCreateContext(pf, NULL, &ctx))
		return 1;
	CGLSetCurrentContext(ctx);
	GLuint fbo, color;
	glGenFramebuffersEXT(1, &fbo);
	glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
	glGenRenderbuffersEXT(1, &color);
	glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, color);
	glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_RGBA8, 4, 4);
	glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT, color);
	glViewport(0, 0, 4, 4);
	const char *vs = "#version 120\nattribute vec4 p;\nvoid main(){ gl_Position = p; }\n";
	const char *fs = "#version 120\nuniform sampler2DShadow s0;\nuniform sampler2D s1;\n"
		"void main(){ gl_FragColor = shadow2D(s0, vec3(0.5,0.5,0.5)) + texture2D(s1, vec2(0.5)); }\n";
	GLuint v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER), prog = glCreateProgram();
	glShaderSource(v, 1, &vs, NULL); glCompileShader(v);
	glShaderSource(f, 1, &fs, NULL); glCompileShader(f);
	glAttachShader(prog, v); glAttachShader(prog, f); glBindAttribLocation(prog, 0, "p"); glLinkProgram(prog);
	glUseProgram(prog);
	glUniform1i(glGetUniformLocation(prog, "s0"), 0);
	glUniform1i(glGetUniformLocation(prog, "s1"), 1);
	float tri[] = { -1, -1, 0, 1, 3, -1, 0, 1, -1, 3, 0, 1 };
	GLuint vb;
	glGenBuffers(1, &vb); glBindBuffer(GL_ARRAY_BUFFER, vb);
	glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, 0); glEnableVertexAttribArray(0);
	GLuint rgba = make_tex(GL_RGBA8, 0, GL_LINEAR, GL_REPEAT, 0);
	struct { const char *name; GLenum fmt; int cmp; GLenum filter, wrap; int border; GLenum s1fmt; int unit2; } cases[] = {
		{ "d24s8-cmp-linear-clamp", GL_DEPTH24_STENCIL8_EXT, 1, GL_LINEAR, GL_CLAMP_TO_EDGE, 0, GL_RGBA8, 0 },
		{ "d24s8-cmp-nearest-repeat", GL_DEPTH24_STENCIL8_EXT, 1, GL_NEAREST, GL_REPEAT, 0, GL_RGBA8, 0 },
		{ "d24s8-cmp-linear-border", GL_DEPTH24_STENCIL8_EXT, 1, GL_LINEAR, GL_CLAMP_TO_BORDER, 1, GL_RGBA8, 0 },
		{ "d24s8-nocmp-linear", GL_DEPTH24_STENCIL8_EXT, 0, GL_LINEAR, GL_CLAMP_TO_EDGE, 0, GL_RGBA8, 0 },
		{ "d24-cmp-nearest-repeat", GL_DEPTH_COMPONENT24, 1, GL_NEAREST, GL_REPEAT, 0, GL_RGBA8, 0 },
		{ "rgba8-on-shadow", GL_RGBA8, 0, GL_LINEAR, GL_REPEAT, 0, GL_RGBA8, 0 },
		{ "rgba8-cmp-on-shadow", GL_RGBA8, 1, GL_LINEAR, GL_REPEAT, 0, GL_RGBA8, 0 },
		{ "none-on-shadow", 0, 0, 0, 0, 0, GL_RGBA8, 0 },
		{ "d24s8-cmp-linear-clamp+unit2-depthcmp", GL_DEPTH24_STENCIL8_EXT, 1, GL_LINEAR, GL_CLAMP_TO_EDGE, 0, GL_RGBA8, 1 },
		{ "d24s8-cmp-linear-clamp+s1-nearest", GL_DEPTH24_STENCIL8_EXT, 1, GL_LINEAR, GL_CLAMP_TO_EDGE, 0, 1, 0 },
	};
	for (unsigned i = 0; i < sizeof cases / sizeof *cases; i++) {
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D, cases[i].unit2 ? make_tex(GL_DEPTH24_STENCIL8_EXT, 1, GL_NEAREST, GL_REPEAT, 0) : 0);
		glActiveTexture(GL_TEXTURE1);
		if (cases[i].s1fmt == 1)
			glBindTexture(GL_TEXTURE_2D, make_tex(GL_RGBA8, 0, GL_NEAREST, GL_REPEAT, 0));
		else
			glBindTexture(GL_TEXTURE_2D, rgba);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, cases[i].fmt ? make_tex(cases[i].fmt, cases[i].cmp, cases[i].filter, cases[i].wrap, cases[i].border) : 0);
		fprintf(stderr, "CASE %s\n", cases[i].name);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glFinish();
	}
	// Unit 1 (used, sampler2D) and unit 3 (unused) with other textures; unit 0 an RGBA8 texture.
	struct { const char *name; int unit; GLenum target, fmt, type; int size; } more[] = {
		{ "u1-2d-rgba8-1x1-nearest", 1, GL_TEXTURE_2D, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
		{ "u1-2d-rgba16f", 1, GL_TEXTURE_2D, GL_RGBA16F_ARB, GL_FLOAT, 1 },
		{ "u1-cube-rgba8", 1, GL_TEXTURE_CUBE_MAP, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
		{ "u1-3d-rgba8", 1, GL_TEXTURE_3D, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
		{ "u3-cube-rgba8", 3, GL_TEXTURE_CUBE_MAP, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
		{ "u3-3d-rgba8", 3, GL_TEXTURE_3D, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
		{ "u3-2d-rgba16f", 3, GL_TEXTURE_2D, GL_RGBA16F_ARB, GL_FLOAT, 1 },
		{ "u3-2d-rgba8", 3, GL_TEXTURE_2D, GL_RGBA8, GL_UNSIGNED_BYTE, 1 },
	};
	for (unsigned i = 0; i < sizeof more / sizeof *more; i++) {
		for (int u = 1; u < 4; u++) {
			glActiveTexture(GL_TEXTURE0 + u);
			glBindTexture(GL_TEXTURE_2D, u == 1 ? rgba : 0);
			glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
			glBindTexture(GL_TEXTURE_3D, 0);
		}
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, rgba);
		glActiveTexture(GL_TEXTURE0 + more[i].unit);
		if (more[i].unit == 1)
			glBindTexture(GL_TEXTURE_2D, 0);
		glBindTexture(more[i].target, make_other(more[i].target, more[i].fmt, more[i].type, more[i].size));
		fprintf(stderr, "CASE %s\n", more[i].name);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glFinish();
	}
	// Two targets bound on one unit at once (a 2D and a cube texture), as the old replay could leave them.
	struct { const char *name; int unit; GLenum extra; } multi[] = {
		{ "u1-2d+cube", 1, GL_TEXTURE_CUBE_MAP }, { "u1-2d+3d", 1, GL_TEXTURE_3D }, { "u3-2d+cube", 3, GL_TEXTURE_CUBE_MAP },
	};
	for (unsigned i = 0; i < sizeof multi / sizeof *multi; i++) {
		for (int u = 1; u < 4; u++) {
			glActiveTexture(GL_TEXTURE0 + u);
			glBindTexture(GL_TEXTURE_2D, u == 1 ? rgba : 0);
			glBindTexture(GL_TEXTURE_CUBE_MAP, 0);
			glBindTexture(GL_TEXTURE_3D, 0);
		}
		glActiveTexture(GL_TEXTURE0 + multi[i].unit);
		if (multi[i].unit != 1)
			glBindTexture(GL_TEXTURE_2D, rgba);
		glBindTexture(multi[i].extra, make_other(multi[i].extra, GL_RGBA8, GL_UNSIGNED_BYTE, 1));
		fprintf(stderr, "CASE %s\n", multi[i].name);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glFinish();
	}
	return 0;
}
