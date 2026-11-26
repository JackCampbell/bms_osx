/* Exercise SDL's legacy CGL context and pixel-sized presentation without showing a window. */
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

static int pixel(int x, int y, GLubyte red, GLubyte green)
{
    GLubyte data[4] = {0};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, data);
    printf("pixel %d,%d = %u %u %u %u\n", x, y, data[0], data[1], data[2], data[3]);
    return data[0] == red && data[1] == green;
}

int main(int argc, char **argv)
{
    SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    int display = argc > 1 ? atoi(argv[1]) : 0;
    if (display < 0 || display >= SDL_GetNumVideoDisplays()) {
        fprintf(stderr, "SDL display %d is unavailable\n", display);
        SDL_Quit();
        return 1;
    }
    int position = SDL_WINDOWPOS_UNDEFINED_DISPLAY(display);
    SDL_Window *window = SDL_CreateWindow("", position, position,
                                          64, 48, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN |
                                          SDL_WINDOW_ALLOW_HIGHDPI);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : NULL;
    if (!context || !(SDL_GetWindowFlags(window) & SDL_WINDOW_HIDDEN)) {
        fprintf(stderr, "SDL hidden context: %s\n", SDL_GetError());
        if (context) SDL_GL_DeleteContext(context);
        if (window) SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    int points_w, points_h, pixels_w, pixels_h;
    SDL_GetWindowSize(window, &points_w, &points_h);
    SDL_GL_GetDrawableSize(window, &pixels_w, &pixels_h);
    printf("SDL %s, %s, window %dx%d points, drawable %dx%d pixels\n",
           glGetString(GL_VERSION), SDL_GetDisplayName(SDL_GetWindowDisplayIndex(window)),
           points_w, points_h, pixels_w, pixels_h);
    GLuint fbo, tex;
    glGenFramebuffersEXT(1, &fbo);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, tex, 0);
    GLenum completeness = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT);
    glViewport(0, 0, 8, 8);
    glClearColor(0, 1, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, 8, 4);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDisable(GL_SCISSOR_TEST);
    glBindFramebufferEXT(GL_DRAW_FRAMEBUFFER_EXT, 0);
    glViewport(0, 0, pixels_w, pixels_h);
    glBlitFramebufferEXT(0, 0, 8, 8, 0, pixels_h, pixels_w, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebufferEXT(GL_READ_FRAMEBUFFER_EXT, 0);
    glReadBuffer(GL_BACK);
    int pass = completeness == GL_FRAMEBUFFER_COMPLETE_EXT;
    pass &= pixel(pixels_w - 1, 0, 0, 255);
    pass &= pixel(pixels_w - 1, pixels_h - 1, 255, 0);
    GLenum error = glGetError();
    printf("%s default framebuffer, Y flip and pixel extents GL=0x%x\n",
           pass && error == GL_NO_ERROR ? "PASS" : "FAIL", error);
    CGLContextObj current = CGLGetCurrentContext();
    GLint off = -1, on = -1;
    const GLint zero = 0, one = 1;
    int interval_ok = current && CGLSetParameter(current, kCGLCPSwapInterval, &zero) == kCGLNoError &&
        CGLGetParameter(current, kCGLCPSwapInterval, &off) == kCGLNoError &&
        CGLSetParameter(current, kCGLCPSwapInterval, &one) == kCGLNoError &&
        CGLGetParameter(current, kCGLCPSwapInterval, &on) == kCGLNoError &&
        off == 0 && on == 1;
    printf("%s CGL swap interval on the SDL context, off=%d on=%d\n",
           interval_ok ? "PASS" : "FAIL", off, on);
    pass &= interval_ok;
    glDeleteTextures(1, &tex);
    glDeleteFramebuffersEXT(1, &fbo);
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return !pass || error != GL_NO_ERROR;
}
