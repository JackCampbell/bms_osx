/* Compile retail QML ShaderEffect GLSL as GLSL 1.20 in a CGL legacy context. */
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *kPrefix =
	"#version 120\n";

static int compile(const char *name, const char *src)
{
	char buf[16384];
	snprintf(buf, sizeof(buf), "%s%s", kPrefix, src);
	GLuint sh = glCreateShader(GL_FRAGMENT_SHADER);
	const char *p = buf;
	glShaderSource(sh, 1, &p, NULL);
	glCompileShader(sh);
	GLint ok = 0;
	glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
	char log[2048];
	GLsizei n = 0;
	glGetShaderInfoLog(sh, sizeof(log), &n, log);
	printf("%s: %s\n", name, ok ? "ok" : "FAIL");
	if (n && (!ok || getenv("GLSL_VERBOSE")))
		fwrite(log, 1, (size_t)n, stdout);
	glDeleteShader(sh);
	return ok ? 0 : 1;
}

int main(void)
{
	CGLPixelFormatAttribute attrs[] = {
		kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_Legacy,
		kCGLPFAColorSize, (CGLPixelFormatAttribute)24,
		kCGLPFAAlphaSize, (CGLPixelFormatAttribute)8,
		kCGLPFAAllowOfflineRenderers,
		0
	};
	CGLPixelFormatObj pix = NULL;
	GLint nvs = 0;
	if (CGLChoosePixelFormat(attrs, &pix, &nvs) || !pix)
	{
		fprintf(stderr, "CGLChoosePixelFormat failed\n");
		return 1;
	}
	CGLContextObj ctx = NULL;
	if (CGLCreateContext(pix, NULL, &ctx) || !ctx)
	{
		fprintf(stderr, "CGLCreateContext failed\n");
		return 1;
	}
	CGLSetCurrentContext(ctx);
	printf("GL_VERSION %s\n", glGetString(GL_VERSION) ? (const char *)glGetString(GL_VERSION) : "?");
	printf("GL_SHADING_LANGUAGE_VERSION %s\n",
		glGetString(GL_SHADING_LANGUAGE_VERSION) ? (const char *)glGetString(GL_SHADING_LANGUAGE_VERSION) : "?");

	int fail = 0;
	fail += compile("scanlines",
		"varying vec2 qt_TexCoord0;\n"
		"uniform sampler2D source;\n"
		"uniform float qt_Opacity;\n"
		"uniform float scanlineGap;\n"
		"void main() {\n"
		"  vec4 color = texture2D(source, qt_TexCoord0);\n"
		"  if (mod(floor(gl_FragCoord.y), 2.0) >= 1.0) color *= scanlineGap;\n"
		"  gl_FragColor = color * qt_Opacity;\n"
		"}\n");
	fail += compile("solid-scanlines",
		"uniform vec4 color;\n"
		"uniform float qt_Opacity;\n"
		"uniform float scanlineGap;\n"
		"void main() {\n"
		"  vec4 result = color;\n"
		"  if (mod(floor(gl_FragCoord.y), 2.0) >= 1.0) result *= scanlineGap;\n"
		"  gl_FragColor = result * qt_Opacity;\n"
		"}\n");
	fail += compile("team-accent",
		"varying vec2 qt_TexCoord0;\n"
		"uniform float qt_Opacity;\n"
		"uniform vec4 accent;\n"
		"uniform float scanlineGap;\n"
		"void main() {\n"
		"  float strength = qt_TexCoord0.y;\n"
		"  if (mod(floor(gl_FragCoord.y), 2.0) >= 1.0) strength *= scanlineGap;\n"
		"  gl_FragColor = vec4(accent.rgb, 1.0) * strength * qt_Opacity;\n"
		"}\n");
	CGLDestroyContext(ctx);
	CGLDestroyPixelFormat(pix);
	return fail;
}
