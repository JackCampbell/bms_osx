/* Windowless CGL legacy pixel tests for Black Mesa's render targets. */
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static GLuint framebuffer;
static int failed;
static const GLfloat triangle[] = {-1,-1, 3,-1, -1,3};
static const char *vertex = "#version 120\n"
    "attribute vec2 v0; void main() { gl_Position = vec4(v0, 0.0, 1.0); }";
static const char *solid = "#version 120\n"
    "void main() { gl_FragData[0] = vec4(0.25, 0.5, 0.75, 1.0); }";

static void check(const char *name, int pass)
{
    GLenum error = glGetError();
    pass = pass && error == GL_NO_ERROR;
    printf("%s %s GL=0x%x\n", pass ? "PASS" : "FAIL", name, error);
    failed |= !pass;
}

static GLuint compile(GLenum type, const char *text)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, NULL);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "%s\n%s\n", text, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static GLuint program(const char *vs, const char *ps)
{
    GLuint v = compile(GL_VERTEX_SHADER, vs);
    GLuint p = compile(GL_FRAGMENT_SHADER, ps);
    GLuint result = glCreateProgram();
    if (v) glAttachShader(result, v);
    if (p) glAttachShader(result, p);
    glBindAttribLocation(result, 0, "v0");
    glLinkProgram(result);
    glDeleteShader(v);
    glDeleteShader(p);
    GLint success;
    glGetProgramiv(result, GL_LINK_STATUS, &success);
    if (!success || !v || !p) {
        char log[1024];
        glGetProgramInfoLog(result, sizeof(log), NULL, log);
        fprintf(stderr, "%s\n", log);
        glDeleteProgram(result);
        return 0;
    }
    return result;
}

static GLuint texture(GLenum internal, GLenum format, GLenum type, const void *data)
{
    GLuint result;
    glGenTextures(1, &result);
    glBindTexture(GL_TEXTURE_2D, result);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, 8, 8, 0, format, type, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return result;
}

static void attach(GLenum target, GLuint tex)
{
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, target, GL_TEXTURE_2D, tex, 0);
}

static int complete(void)
{
    return glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT;
}

static int read_red(GLenum color, float expected)
{
    GLfloat pixel[4] = {0};
    glReadBuffer(color);
    glReadPixels(4, 4, 1, 1, GL_RGBA, GL_FLOAT, pixel);
    printf("red=%0.4f expected=%0.4f ", pixel[0], expected);
    return fabsf(pixel[0] - expected) < 0.008f;
}

static int draw_red(GLuint shader, float expected)
{
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(shader);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    return shader && read_red(GL_COLOR_ATTACHMENT0_EXT, expected);
}

static void formats(GLuint shader)
{
    const struct {
        const char *name;
        GLenum internal, format, type;
    } cases[] = {
        {"R16F", GL_R16F, GL_RED, GL_HALF_FLOAT},
        {"R32F", GL_R32F, GL_RED, GL_FLOAT},
        {"RG16F", GL_RG16F, GL_RG, GL_HALF_FLOAT},
        {"RG16", GL_RG16, GL_RG, GL_UNSIGNED_SHORT},
        {"RGBA16F", GL_RGBA16F_ARB, GL_RGBA, GL_HALF_FLOAT},
        {"RGB10_A2 RGBA", GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV},
        {"RGB10_A2 BGRA", GL_RGB10_A2, GL_BGRA, GL_UNSIGNED_INT_2_10_10_10_REV},
    };
    GLuint depth = texture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
    attach(GL_DEPTH_ATTACHMENT_EXT, depth);
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        GLuint color = texture(cases[i].internal, cases[i].format, cases[i].type, NULL);
        attach(GL_COLOR_ATTACHMENT0_EXT, color);
        check(cases[i].name, complete() && draw_red(shader, 0.25f));
        glDeleteTextures(1, &color);
    }
    GLuint colors[] = {
        texture(GL_R16F, GL_RED, GL_HALF_FLOAT, NULL),
        texture(GL_RG16F, GL_RG, GL_HALF_FLOAT, NULL),
        texture(GL_RGBA16F_ARB, GL_RGBA, GL_HALF_FLOAT, NULL),
    };
    const GLenum outputs[] = {
        GL_COLOR_ATTACHMENT0_EXT, GL_COLOR_ATTACHMENT1_EXT, GL_COLOR_ATTACHMENT2_EXT,
    };
    for (int i = 0; i < 3; ++i) attach(outputs[i], colors[i]);
    glDrawBuffers(3, outputs);
    GLuint mrt = program(vertex, "#version 120\nvoid main() {"
                         "gl_FragData[0]=vec4(0.25); gl_FragData[1]=vec4(0.375);"
                         "gl_FragData[2]=vec4(0.5); }");
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(mrt);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glColorMaskIndexedEXT(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    int pass = mrt && complete();
    pass &= read_red(outputs[0], 0.5f);
    pass &= read_red(outputs[1], 0.375f);
    pass &= read_red(outputs[2], 1.0f);
    check("mixed MRT masks and additive blend", pass);
    glDisable(GL_BLEND);
    glColorMaskIndexedEXT(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDrawBuffers(1, outputs);
    glReadBuffer(outputs[0]);
    glDeleteProgram(mrt);
    glDeleteTextures(3, colors);
    glDeleteTextures(1, &depth);
}

static void shadows(GLuint shader)
{
    GLuint packed = texture(GL_DEPTH24_STENCIL8_EXT, GL_DEPTH_STENCIL_EXT,
                            GL_UNSIGNED_INT_24_8_EXT, NULL);
    attach(GL_DEPTH_ATTACHMENT_EXT, packed);
    attach(GL_STENCIL_ATTACHMENT_EXT, packed);
    glDepthMask(GL_TRUE);
    glClearDepth(0.625);
    glClearStencil(73);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    GLubyte stencil = 0;
    glReadPixels(4, 4, 1, 1, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, &stencil);
    check("D24S8 draw and stencil readback", complete() && draw_red(shader, 0.25f) && stencil == 73);
    attach(GL_STENCIL_ATTACHMENT_EXT, 0);
    glDeleteTextures(1, &packed);

    GLint color;
    glGetFramebufferAttachmentParameterivEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT,
                                               GL_FRAMEBUFFER_ATTACHMENT_OBJECT_NAME_EXT, &color);
    GLuint depth = texture(GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, NULL);
    attach(GL_COLOR_ATTACHMENT0_EXT, 0);
    attach(GL_DEPTH_ATTACHMENT_EXT, depth);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_ALWAYS);
    glUseProgram(shader);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    check("D24 depth-only draw", complete());
    glDisable(GL_DEPTH_TEST);
    attach(GL_DEPTH_ATTACHMENT_EXT, 0);
    attach(GL_COLOR_ATTACHMENT0_EXT, (GLuint)color);
    glDrawBuffer(GL_COLOR_ATTACHMENT0_EXT);
    glReadBuffer(GL_COLOR_ATTACHMENT0_EXT);
    glBindTexture(GL_TEXTURE_2D, depth);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    GLuint shadow = program(vertex, "#version 120\nuniform sampler2DShadow s; void main() {"
                            "float pass = shadow2D(s, vec3(0.5,0.5,0.4)).r;"
                            "float fail = shadow2D(s, vec3(0.5,0.5,0.6)).r;"
                            "gl_FragColor = vec4(0.25*pass+0.5*fail); }");
    check("D24 shadow compare", draw_red(shadow, 0.25f));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    check("single-level shadow sampling with a mip filter", draw_red(shadow, 0.25f));
    glDeleteProgram(shadow);
    glDeleteTextures(1, &depth);
}

static void transfer(GLuint shader, GLuint linear)
{
    GLuint srgb = texture(GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    attach(GL_COLOR_ATTACHMENT0_EXT, srgb);
    glEnable(GL_FRAMEBUFFER_SRGB_EXT);
    check("sRGB write", complete() && draw_red(shader, 0.5371f));
    glDisable(GL_FRAMEBUFFER_SRGB_EXT);
    attach(GL_COLOR_ATTACHMENT0_EXT, linear);
    GLuint sample = program(vertex, "#version 120\nuniform sampler2D s; void main() {"
                            "gl_FragColor=texture2D(s,vec2(0.5)); }");
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SRGB_DECODE_EXT, GL_DECODE_EXT);
    check("sRGB sampling with decode", draw_red(sample, 0.25f));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_SRGB_DECODE_EXT, GL_SKIP_DECODE_EXT);
    check("sRGB sampling without decode", draw_red(sample, 0.5371f));

    GLuint source;
    glGenFramebuffersEXT(1, &source);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, source);
    attach(GL_COLOR_ATTACHMENT0_EXT, srgb);
    glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, framebuffer);
    glBlitFramebufferEXT(0, 0, 8, 8, 0, 0, 8, 8, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, framebuffer);
    check("sRGB to linear raw blit with conversion disabled", read_red(GL_COLOR_ATTACHMENT0_EXT, 0.5371f));

    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, source);
    GLuint msaa;
    glGenRenderbuffersEXT(1, &msaa);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, msaa);
    glRenderbufferStorageMultisampleEXT(GL_RENDERBUFFER_EXT, 4, GL_RGBA8, 8, 8);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_RENDERBUFFER_EXT, msaa);
    int pass = complete();
    glUseProgram(shader);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, framebuffer);
    glBlitFramebufferEXT(0, 0, 8, 8, 0, 0, 8, 8, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, framebuffer);
    check("4x MSAA resolve", pass && read_red(GL_COLOR_ATTACHMENT0_EXT, 0.25f));

    GLuint rg = texture(GL_RG16F, GL_RG, GL_HALF_FLOAT, NULL);
    attach(GL_COLOR_ATTACHMENT0_EXT, rg);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, source);
    glRenderbufferStorageMultisampleEXT(GL_RENDERBUFFER_EXT, 4, GL_RG16F, 8, 8);
    pass = complete();
    glUseProgram(shader);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, framebuffer);
    glBlitFramebufferEXT(0, 0, 8, 8, 0, 0, 8, 8, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, framebuffer);
    GLfloat rg_pixel[4] = {};
    glReadPixels(4, 4, 1, 1, GL_RGBA, GL_FLOAT, rg_pixel);
    printf("RG16F=%g %g ", rg_pixel[0], rg_pixel[1]);
    check("4x RG16F resolve", pass && fabsf(rg_pixel[0] - 0.25f) < 0.008f &&
          fabsf(rg_pixel[1] - 0.5f) < 0.008f);
    attach(GL_COLOR_ATTACHMENT0_EXT, linear);
    glDeleteTextures(1, &rg);
    glDeleteRenderbuffersEXT(1, &msaa);
    glDeleteFramebuffersEXT(1, &source);
    glDeleteProgram(sample);
    glDeleteTextures(1, &srgb);
}

static void uniforms_and_lod(void)
{
    GLint uniforms, texture_limit;
    GLfloat anisotropy;
    glGetIntegerv(GL_MAX_VERTEX_UNIFORM_COMPONENTS, &uniforms);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &texture_limit);
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &anisotropy);
    printf("vertex uniform components=%d max texture=%d anisotropy=%g UBO=%s\n",
           uniforms, texture_limit, anisotropy,
           strstr((const char *)glGetString(GL_EXTENSIONS), "GL_ARB_uniform_buffer_object ") ? "yes" : "no");
    GLuint param = program("#version 120\nattribute vec2 v0; uniform vec4 vc[256], vcscreen;"
                          "uniform int i; varying vec4 c; void main() {"
                          "gl_Position=vec4(v0,0.0,1.0); c=vc[i]+vcscreen; }",
                          "#version 120\nvarying vec4 c; void main() { gl_FragColor=c; }");
    glUseProgram(param);
    glUniform1i(glGetUniformLocation(param, "i"), 255);
    glUniform4f(glGetUniformLocation(param, "vc[255]"), 0.125f, 0, 0, 0);
    glUniform4f(glGetUniformLocation(param, "vcscreen"), 0.125f, 0, 0, 0);
    check("256 vertex constants with dynamic indexing", draw_red(param, 0.25f));
    glDeleteProgram(param);

    GLubyte texels[8 * 8 * 4];
    memset(texels, 64, sizeof(texels));
    GLuint tex = texture(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, texels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    GLuint lod = program(vertex, "#version 120\n#extension GL_ARB_shader_texture_lod : require\n"
                         "uniform sampler2D s; void main() {"
                         "gl_FragColor=0.5*(texture2DLod(s,vec2(0.5),0.0)+"
                         "texture2DGradARB(s,vec2(0.5),vec2(0.01),vec2(0.01))); }");
    check("fragment explicit LOD and gradients", draw_red(lod, 0.25f));
    glDeleteProgram(lod);
    glDeleteTextures(1, &tex);
}

static void streaming(GLuint shader)
{
    GLuint buffer;
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(triangle), NULL, GL_DYNAMIC_DRAW);
    glBufferParameteriAPPLE(GL_ARRAY_BUFFER, GL_BUFFER_FLUSHING_UNMAP_APPLE, GL_FALSE);
    void *mapped = glMapBuffer(GL_ARRAY_BUFFER, GL_WRITE_ONLY);
    if (mapped) {
        memcpy(mapped, triangle, sizeof(triangle));
        glFlushMappedBufferRangeAPPLE(GL_ARRAY_BUFFER, 0, sizeof(triangle));
    }
    int unmapped = mapped && glUnmapBuffer(GL_ARRAY_BUFFER);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
    GLuint query;
    glGenQueries(1, &query);
    glBeginQuery(GL_SAMPLES_PASSED, query);
    glUseProgram(shader);
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEndQuery(GL_SAMPLES_PASSED);
    GLuint fence;
    glGenFencesAPPLE(1, &fence);
    glSetFenceAPPLE(fence);
    glFinishFenceAPPLE(fence);
    int fence_pass = glTestFenceAPPLE(fence);
    GLsync sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    GLenum wait = glClientWaitSync(sync, GL_SYNC_FLUSH_COMMANDS_BIT, 1000000000);
    int sync_pass = wait == GL_ALREADY_SIGNALED || wait == GL_CONDITION_SATISFIED;
    GLuint count = 0;
    glGetQueryObjectuiv(query, GL_QUERY_RESULT, &count);
    check("streamed VBO and APPLE flush", unmapped && read_red(GL_COLOR_ATTACHMENT0_EXT, 0.25f));
    check("occlusion query", count == 64);
    check("APPLE fence and ARB sync", fence_pass && sync_pass);
    glDeleteSync(sync);
    glDeleteFencesAPPLE(1, &fence);
    glDeleteQueries(1, &query);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, triangle);
    glDeleteBuffers(1, &buffer);
}

static void vertex_and_texture(void)
{
    static const GLubyte colors[][4] = {{0,0,64,255}, {0,0,64,255}, {0,0,64,255}};
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, GL_BGRA, GL_UNSIGNED_BYTE, GL_TRUE, 0, colors);
    GLuint bgra = program("#version 120\nattribute vec2 v0; attribute vec4 v1; varying vec4 color;"
                         "void main() { gl_Position=vec4(v0,0.0,1.0); color=v1; }",
                         "#version 120\nvarying vec4 color; void main() { gl_FragColor=color; }");
    if (bgra) {
        glBindAttribLocation(bgra, 1, "v1");
        glLinkProgram(bgra);
    }
    check("normalized BGRA vertex colors", draw_red(bgra, 0.25f));
    glDisableVertexAttribArray(1);
    glDeleteProgram(bgra);

    GLuint clipped = program("#version 120\nattribute vec2 v0; void main() {"
                             "gl_Position=vec4(v0,0.0,1.0); gl_ClipVertex=gl_Position; }", solid);
    GLdouble plane[] = {1, 0, 0, 0};
    glClipPlane(GL_CLIP_PLANE0, plane);
    glEnable(GL_CLIP_PLANE0);
    int kept = draw_red(clipped, 0.25f);
    GLfloat outside[4] = {0};
    glReadPixels(1, 4, 1, 1, GL_RGBA, GL_FLOAT, outside);
    check("gl_ClipVertex clips half the draw", kept && outside[0] == 0.0f);
    glDisable(GL_CLIP_PLANE0);
    glDeleteProgram(clipped);

    const GLubyte dxt1[] = {0x00, 0xf8, 0x00, 0x00, 0, 0, 0, 0};
    const GLubyte dxt3[] = {255,255,255,255,255,255,255,255, 0x00,0xf8,0x00,0x00,0,0,0,0};
    const GLubyte dxt5[] = {255,0,0,0,0,0,0,0, 0x00,0xf8,0x00,0x00,0,0,0,0};
    const struct {
        GLenum format;
        const GLubyte *data;
        GLsizei length;
        const char *name;
    } blocks[] = {
        {GL_COMPRESSED_RGB_S3TC_DXT1_EXT, dxt1, sizeof(dxt1), "DXT1"},
        {GL_COMPRESSED_RGBA_S3TC_DXT3_EXT, dxt3, sizeof(dxt3), "DXT3"},
        {GL_COMPRESSED_RGBA_S3TC_DXT5_EXT, dxt5, sizeof(dxt5), "DXT5"},
    };
    GLuint compressed;
    glGenTextures(1, &compressed);
    glBindTexture(GL_TEXTURE_2D, compressed);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4.0f);
    GLfloat anisotropy;
    glGetTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, &anisotropy);
    GLuint sample = program(vertex, "#version 120\nuniform sampler2D s; void main() {"
                            "gl_FragColor=texture2D(s,gl_FragCoord.xy/vec2(8.0)); }");
    for (size_t i = 0; i < sizeof(blocks) / sizeof(*blocks); ++i) {
        glCompressedTexImage2D(GL_TEXTURE_2D, 0, blocks[i].format, 4, 4, 0,
                               blocks[i].length, blocks[i].data);
        check(blocks[i].name, anisotropy == 4.0f && draw_red(sample, 1.0f));
    }
    glDeleteProgram(sample);
    glDeleteTextures(1, &compressed);
}

int main(void)
{
    CGLPixelFormatAttribute attributes[] = {
        kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_Legacy,
        kCGLPFAAccelerated, 0,
    };
    CGLPixelFormatObj format = NULL;
    CGLContextObj context = NULL;
    GLint count = 0;
    CGLError error = CGLChoosePixelFormat(attributes, &format, &count);
    if (!error && format) {
        error = CGLCreateContext(format, NULL, &context);
        CGLReleasePixelFormat(format);
    }
    if (!error && context) error = CGLSetCurrentContext(context);
    if (error || !context) {
        fprintf(stderr, "CGL legacy context: %s\n", CGLErrorString(error));
        if (context) CGLReleaseContext(context);
        return 1;
    }
    printf("%s / GLSL %s\n", glGetString(GL_VERSION), glGetString(GL_SHADING_LANGUAGE_VERSION));
    glGenFramebuffersEXT(1, &framebuffer);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, framebuffer);
    glViewport(0, 0, 8, 8);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, triangle);
    glEnableVertexAttribArray(0);
    GLuint shader = program(vertex, solid);
    formats(shader);
    GLuint color = texture(GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    attach(GL_COLOR_ATTACHMENT0_EXT, color);
    check("generic attribute zero", complete() && draw_red(shader, 0.25f));
    shadows(shader);
    transfer(shader, color);
    uniforms_and_lod();
    streaming(shader);
    vertex_and_texture();
    GLint interval = 1, actual = -1;
    CGLError set = CGLSetParameter(context, kCGLCPSwapInterval, &interval);
    CGLError get = CGLGetParameter(context, kCGLCPSwapInterval, &actual);
    check("CGL swap interval setting", !set && !get && actual == interval);
    glDeleteProgram(shader);
    glDeleteTextures(1, &color);
    glDeleteFramebuffersEXT(1, &framebuffer);
    CGLSetCurrentContext(NULL);
    CGLReleaseContext(context);
    return failed;
}
