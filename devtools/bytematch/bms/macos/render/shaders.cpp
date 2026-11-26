/* Compile retail shader combos and link the pairs listed in glbaseshaders.cfg. */
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <OpenGL/glext.h>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "tier1/utlbuffer.h"
#include "dx9asmtogl2.h"

void GLMDebugPrintf(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    vfprintf(stderr, format, arguments);
    va_end(arguments);
}

struct Source {
    uint32 static_index;
    uint32 dynamic_index;
    std::vector<uint32> code;
};

static bool read_word(std::istream &stream, uint32 &value)
{
    return bool(stream.read(reinterpret_cast<char *>(&value), sizeof(value)));
}

static int shadow_mask(const std::string &name)
{
    if (name.find("csmshadowbuffer_ps") != std::string::npos) return 1 << 1;
    if (name.find("gblight_ps") != std::string::npos) return 1 << 3;
    return 0;
}

static uint32 centroid_mask(const std::string &name)
{
    static const std::pair<const char *, uint32> masks[] = {
        {"gbbrush_gbuffer_", 1 << 3}, {"gbbrush_linux_", 12}, {"gbbrush_", 12},
        {"lightmappedcleaned_", 12}, {"lightmappedgeneric_", 12}, {"lightmappedreflective_", 192},
        {"shadow_", 31}, {"shatteredglass_", 4}, {"water_", 192},
        {"worldvertexalpha_", 2}, {"worldvertextransition_", 2},
    };
    for (const auto &mask : masks) {
        if (name.find(mask.first) != std::string::npos) return mask.second;
    }
    return 0;
}

static GLuint compile(const std::string &name, Source &source, bool verbose, unsigned &translated)
{
    const bool is_vertex = source.code[0] >> 16 == 0xfffe;
    uint32 options = D3DToGL_OptionUseEnvParams;
    if (is_vertex)
        options |= D3DToGL_OptionDoFixupZ | D3DToGL_OptionDoFixupY | D3DToGL_OptionDoUserClipPlanes;
    static const std::string extensions = std::string(" ") +
        reinterpret_cast<const char *>(glGetString(GL_EXTENSIONS)) + " ";
    if (extensions.find(" GL_ARB_shader_texture_lod ") != std::string::npos)
        options |= D3DToGL_OptionLegacyTextureLOD;
    CUtlBuffer buffer(1000, 500000, CUtlBuffer::TEXT_BUFFER);
    D3DToGL translator;
    bool vertex_shader = false;
    if (verbose)
        fprintf(stderr, "%s static=%u dynamic=%u\n", name.c_str(), source.static_index, source.dynamic_index);
    int status = translator.TranslateShader(source.code.data(), &buffer, &vertex_shader, options,
        is_vertex ? -1 : shadow_mask(name), centroid_mask(name), nullptr);
    if (status || vertex_shader != is_vertex)
        return 0;
    ++translated;
    const char *text = static_cast<const char *>(buffer.Base());
    if (verbose) puts(text);
    GLuint shader = glCreateShader(is_vertex ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[8192];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        fprintf(stderr, "%s static=%u dynamic=%u: %s\n",
                name.c_str(), source.static_index, source.dynamic_index, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

static std::vector<GLuint> compile_file(const std::string &directory, const std::string &name,
                                       const std::set<unsigned> *requested, bool verbose)
{
    std::ifstream stream(directory + "/" + name + ".bin", std::ios::binary);
    uint32 header_centroid;
    if (!read_word(stream, header_centroid)) {
        fprintf(stderr, "Cannot read %s\n", name.c_str());
        return {};
    }
    std::vector<GLuint> shaders;
    unsigned attempted = 0, translated = 0, compiled = 0;
    Source source;
    while (read_word(stream, source.static_index)) {
        uint32 length;
        if (!read_word(stream, source.dynamic_index) || !read_word(stream, length) ||
            length < 8 || length % 4 || length > 131072) {
            fprintf(stderr, "Invalid record in %s\n", name.c_str());
            break;
        }
        if (requested && !requested->count(shaders.size())) {
            stream.seekg(length, std::ios::cur);
            shaders.push_back(0);
            continue;
        }
        source.code.resize(length / 4);
        if (!stream.read(reinterpret_cast<char *>(source.code.data()), length)) break;
        ++attempted;
        GLuint shader = compile(name, source, verbose, translated);
        compiled += shader != 0;
        if (!requested) glDeleteShader(shader);
        shaders.push_back(shader);
        if (requested && shaders.size() > *requested->rbegin()) break;
    }
    printf("%s attempted=%u translated=%u compiled=%u failed=%u\n",
           name.c_str(), attempted, translated, compiled, attempted - compiled);
    return shaders;
}

using ShaderKey = std::pair<std::string, unsigned>;
using ShaderPair = std::pair<ShaderKey, ShaderKey>;

static bool draw_writez(GLuint program)
{
    GLuint fbo, color, depth;
    glGenFramebuffersEXT(1, &fbo);
    glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, fbo);
    glGenTextures(1, &color);
    glBindTexture(GL_TEXTURE_2D, color);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glFramebufferTexture2DEXT(GL_FRAMEBUFFER_EXT, GL_COLOR_ATTACHMENT0_EXT, GL_TEXTURE_2D, color, 0);
    glGenRenderbuffersEXT(1, &depth);
    glBindRenderbufferEXT(GL_RENDERBUFFER_EXT, depth);
    glRenderbufferStorageEXT(GL_RENDERBUFFER_EXT, GL_DEPTH_COMPONENT24, 8, 8);
    glFramebufferRenderbufferEXT(GL_FRAMEBUFFER_EXT, GL_DEPTH_ATTACHMENT_EXT, GL_RENDERBUFFER_EXT, depth);
    bool complete = glCheckFramebufferStatusEXT(GL_FRAMEBUFFER_EXT) == GL_FRAMEBUFFER_COMPLETE_EXT;
    glViewport(0, 0, 8, 8);
    glUseProgram(program);
    const GLfloat identity[] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    glUniform4fv(glGetUniformLocation(program, "vc[4]"), 4, identity);
    glUniform4f(glGetUniformLocation(program, "vc[0]"), 0, 0, 2, 0);
    const GLfloat triangle[] = {-1,-1,0.25f,1, 3,-1,0.25f,1, -1,3,0.25f,1};
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, triangle);
    glEnable(GL_DEPTH_TEST);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLubyte rgba[4] = {};
    GLfloat depth_sample = 0;
    glReadPixels(3, 3, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glReadPixels(3, 3, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth_sample);
    GLenum error = glGetError();
    bool pass = complete && error == GL_NO_ERROR && rgba[0] == 255 && rgba[3] == 255 &&
                depth_sample > 0.249f && depth_sample < 0.251f;
    printf("%s retail writez_vs20/white_ps20 pixel=%u %u %u %u depth=%.5f GL=0x%x\n",
           pass ? "PASS" : "FAIL", rgba[0], rgba[1], rgba[2], rgba[3], depth_sample, error);
    glDisableVertexAttribArray(0);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(0);
    glDeleteRenderbuffersEXT(1, &depth);
    glDeleteTextures(1, &color);
    glDeleteFramebuffersEXT(1, &fbo);
    return pass;
}

static int link_pairs(const std::string &directory)
{
    std::ifstream input(directory + "/pairs.tsv");
    std::map<std::string, std::set<unsigned>> requested;
    std::vector<ShaderPair> pairs;
    ShaderPair pair;
    while (input >> pair.first.first >> pair.first.second >> pair.second.first >> pair.second.second) {
        pairs.push_back(pair);
        requested[pair.first.first].insert(pair.first.second);
        requested[pair.second.first].insert(pair.second.second);
    }
    if (pairs.empty()) return 1;
    std::map<std::string, std::vector<GLuint>> shaders;
    for (const auto &entry : requested)
        shaders[entry.first] = compile_file(directory, entry.first, &entry.second, false);
    std::map<ShaderPair, bool> results;
    std::map<std::string, unsigned> linked_by_name;
    unsigned linked = 0;
    bool pixel_pass = false;
    for (const auto &entry : pairs) {
        const auto &vs = entry.first;
        const auto &ps = entry.second;
        auto result = results.find(entry);
        if (result == results.end()) {
            GLuint vertex = vs.second < shaders[vs.first].size() ? shaders[vs.first][vs.second] : 0;
            GLuint pixel = ps.second < shaders[ps.first].size() ? shaders[ps.first][ps.second] : 0;
            GLint success = 0;
            if (vertex && pixel) {
                GLuint program = glCreateProgram();
                glAttachShader(program, vertex);
                glAttachShader(program, pixel);
                for (unsigned i = 0; i < 16; ++i) {
                    char attribute[16];
                    snprintf(attribute, sizeof(attribute), "v%u", i);
                    glBindAttribLocation(program, i, attribute);
                }
                glLinkProgram(program);
                glGetProgramiv(program, GL_LINK_STATUS, &success);
                if (!success) {
                    char log[8192];
                    glGetProgramInfoLog(program, sizeof(log), nullptr, log);
                    fprintf(stderr, "%s %u / %s %u: %s\n", vs.first.c_str(), vs.second,
                            ps.first.c_str(), ps.second, log);
                }
                if (success && vs == ShaderKey("writez_vs20", 0) && ps == ShaderKey("white_ps20", 0))
                    pixel_pass = draw_writez(program);
                glDeleteProgram(program);
            }
            result = results.emplace(entry, success != 0).first;
        }
        if (result->second) {
            ++linked;
            ++linked_by_name[vs.first];
            ++linked_by_name[ps.first];
        }
    }
    for (const auto &entry : linked_by_name)
        printf("%s linked=%u\n", entry.first.c_str(), entry.second);
    printf("cache pairs=%zu linked=%u failed=%zu\n", pairs.size(), linked, pairs.size() - linked);
    return linked != pairs.size() || !pixel_pass;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "usage: %s DIRECTORY <shader name|--pairs> [--dump]\n", argv[0]);
        return 2;
    }
    CGLPixelFormatAttribute attributes[] = {
        kCGLPFAOpenGLProfile, static_cast<CGLPixelFormatAttribute>(kCGLOGLPVersion_Legacy),
        kCGLPFAAccelerated, static_cast<CGLPixelFormatAttribute>(0),
    };
    CGLPixelFormatObj format = nullptr;
    CGLContextObj context = nullptr;
    GLint count = 0;
    if (CGLChoosePixelFormat(attributes, &format, &count) || !format) return 1;
    CGLError error = CGLCreateContext(format, nullptr, &context);
    CGLReleasePixelFormat(format);
    if (error || CGLSetCurrentContext(context)) {
        if (context) CGLReleaseContext(context);
        return 1;
    }
    int status = 0;
    if (strcmp(argv[2], "--pairs") == 0)
        status = link_pairs(argv[1]);
    else
    {
        std::set<unsigned> requested;
        for (int i = 4; i < argc; ++i)
            requested.insert(static_cast<unsigned>(strtoul(argv[i], nullptr, 10)));
        status = compile_file(argv[1], argv[2], requested.empty() ? nullptr : &requested, argc > 3).empty();
    }
    CGLSetCurrentContext(nullptr);
    CGLReleaseContext(context);
    return status;
}
