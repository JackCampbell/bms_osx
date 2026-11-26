/* Query the active driver's complete extension lists without a window. */
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <stdio.h>

struct texture_format {
    const char *name;
    GLenum internal;
    GLenum format;
    GLenum type;
};

static GLuint attach_texture(GLenum attachment, struct texture_format format)
{
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, format.internal, 8, 8, 0, format.format, format.type, NULL);
    glFramebufferTexture2D(GL_FRAMEBUFFER, attachment, GL_TEXTURE_2D, texture, 0);
    return texture;
}

static int print_framebuffer_status(void)
{
    const struct texture_format formats[] = {
        {"R16F", GL_R16F, GL_RED, GL_HALF_FLOAT},
        {"R32F", GL_R32F, GL_RED, GL_FLOAT},
        {"RG16F", GL_RG16F, GL_RG, GL_HALF_FLOAT},
        {"RG16", GL_RG16, GL_RG, GL_UNSIGNED_SHORT},
        {"RGBA16F", GL_RGBA16F, GL_RGBA, GL_HALF_FLOAT},
        {"RGB10_A2 RGBA", GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV},
        {"RGB10_A2 BGRA", GL_RGB10_A2, GL_BGRA, GL_UNSIGNED_INT_2_10_10_10_REV},
    };
    GLuint fb;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    GLuint depth = attach_texture(GL_DEPTH_ATTACHMENT,
                                  (struct texture_format){"D24", GL_DEPTH_COMPONENT24,
                                                          GL_DEPTH_COMPONENT, GL_UNSIGNED_INT});
    GLenum outputs[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
    glDrawBuffers(1, outputs);

    int failed = 0;
    for (size_t index = 0; index < sizeof(formats) / sizeof(formats[0]); ++index) {
        GLuint color = attach_texture(outputs[0], formats[index]);
        GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        GLenum error = glGetError();
        printf("FBO %s + D24 status=0x%x error=0x%x\n", formats[index].name, status, error);
        failed |= status != GL_FRAMEBUFFER_COMPLETE || error != GL_NO_ERROR;
        glDeleteTextures(1, &color);
    }

    GLuint colors[] = {
        attach_texture(outputs[0], formats[0]),
        attach_texture(outputs[1], formats[2]),
        attach_texture(outputs[2], formats[4]),
    };
    glDrawBuffers(3, outputs);
    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    GLenum error = glGetError();
    printf("FBO R16F/RG16F/RGBA16F + D24 status=0x%x error=0x%x\n", status, error);
    failed |= status != GL_FRAMEBUFFER_COMPLETE || error != GL_NO_ERROR;
    glDeleteTextures(3, colors);
    glDeleteTextures(1, &depth);
    glDeleteFramebuffers(1, &fb);
    return failed;
}

static int print_profile(CGLOpenGLProfile profile, const char *name)
{
    CGLPixelFormatAttribute attributes[] = {
        kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)profile, kCGLPFAAccelerated, 0
    };
    CGLPixelFormatObj format = NULL;
    CGLContextObj context = NULL;
    GLint formats = 0;
    CGLError error = CGLChoosePixelFormat(attributes, &format, &formats);
    if (error == kCGLNoError && formats && format)
        error = CGLCreateContext(format, NULL, &context);
    if (format)
        CGLReleasePixelFormat(format);
    if (!context || error != kCGLNoError) {
        fprintf(stderr, "%s: %s (formats: %d)\n", name, CGLErrorString(error), formats);
        return 1;
    }

    error = CGLSetCurrentContext(context);
    if (error != kCGLNoError) {
        fprintf(stderr, "%s: %s\n", name, CGLErrorString(error));
        CGLReleaseContext(context);
        return 1;
    }
    printf("%s: %s, %s, GLSL %s\n", name, glGetString(GL_VERSION),
           glGetString(GL_RENDERER), glGetString(GL_SHADING_LANGUAGE_VERSION));
    GLint draw_buffers = 0, attachments = 0, max_texture = 0;
    glGetIntegerv(GL_MAX_DRAW_BUFFERS, &draw_buffers);
    glGetIntegerv(GL_MAX_COLOR_ATTACHMENTS, &attachments);
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max_texture);
    printf("max_draw_buffers=%d max_color_attachments=%d max_texture_size=%d\n",
           draw_buffers, attachments, max_texture);

    if (profile == kCGLOGLPVersion_Legacy) {
        printf("%s\n", glGetString(GL_EXTENSIONS));
    } else {
        GLint extension_count = 0;
        glGetIntegerv(GL_NUM_EXTENSIONS, &extension_count);
        for (GLint index = 0; index < extension_count; ++index)
            printf("%s\n", glGetStringi(GL_EXTENSIONS, index));
    }
    int failed = print_framebuffer_status();
    CGLSetCurrentContext(NULL);
    CGLReleaseContext(context);
    return failed;
}

int main(void)
{
    int result = print_profile(kCGLOGLPVersion_Legacy, "legacy");
    result |= print_profile(kCGLOGLPVersion_3_2_Core, "core");
    return result;
}
