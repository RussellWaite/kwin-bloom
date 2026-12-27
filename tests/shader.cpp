// Standalone GLES 3 pixel checks. See docs/development.md for the build command.
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

static void check(bool ok, const std::string &message)
{
    if (!ok) {
        std::cerr << message << '\n';
        std::exit(1);
    }
}

static std::string read(const std::string &path)
{
    std::ifstream file(path);
    check(file.good(), "Cannot read " + path);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

static GLuint compile(GLenum type, const std::string &source)
{
    GLuint shader = glCreateShader(type);
    const char *text = source.c_str();
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);
    GLint ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    char log[4096] = {};
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    check(ok, log);
    return shader;
}

constexpr int size = 17;
using Pixel = std::array<GLubyte, 4>;
using Image = std::array<Pixel, size * size>;
constexpr int centre = size * size / 2;
constexpr Pixel black{0, 0, 0, 255}, red{255, 0, 0, 255}, white{255, 255, 255, 255};

static GLuint program(const std::string &fragment, const std::string &includes)
{
    // Mirror the core path of KWin 6.8.4 GLShader::preprocess for this shader.
    std::string source = "#version 300 es\n#extension GL_OES_EGL_image_external : require\n"
                         "precision highp float;\nprecision highp sampler2D;\nprecision highp sampler3D;\n";
    std::istringstream lines(read(fragment));
    for (std::string line; std::getline(lines, line);) {
        if (line.starts_with("#version")) continue;
        if (line.starts_with("#include \"")) line = read(includes + "/" + line.substr(10, line.size() - 11));
        source += line + "\n";
    }
    GLuint p = glCreateProgram();
    glAttachShader(p, compile(GL_VERTEX_SHADER, R"(#version 300 es
        out vec2 texcoord0;
        void main() {
            texcoord0 = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
            gl_Position = vec4(texcoord0 * 2.0 - 1.0, 0.0, 1.0);
        })"));
    glAttachShader(p, compile(GL_FRAGMENT_SHADER, source));
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    char log[4096] = {};
    glGetProgramInfoLog(p, sizeof(log), nullptr, log);
    check(ok, log);
    return p;
}

static Image render(GLuint p, const Image &input, int view, int mode = 1, int preserve = 1, float outer = .65f)
{
    glUseProgram(p);
    auto u = [p](const char *name) { return glGetUniformLocation(p, name); };
    glUniform1i(u("debugMode"), view);
    glUniform1i(u("colourMode"), mode);
    glUniform1i(u("preserveHighlights"), preserve);
    glUniform1i(u("paletteCount"), 1);
    glUniform3f(u("palette[0]"), 1, 0, 0);
    glUniform1f(u("colourTolerance"), .08f);
    glUniform1f(u("chromaThreshold"), .05f);
    glUniform1f(u("bloomThreshold"), .1f);
    glUniform1f(u("bloomStrength"), .8f);
    glUniform1f(u("innerRadius"), 1.5f);
    glUniform1f(u("outerRadius"), 6);
    glUniform1f(u("innerStrength"), .35f);
    glUniform1f(u("outerStrength"), outer);
    // Identical SDR source and destination, no saturation change or opacity fade.
    const GLfloat identity[] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
    glUniformMatrix4fv(u("colorimetryTransform"), 1, GL_FALSE, identity);
    glUniform1i(u("sourceNamedTransferFunction"), 3);
    glUniform1i(u("destinationNamedTransferFunction"), 3);
    glUniform2f(u("sourceTransferFunctionParams"), 0, 100);
    glUniform2f(u("destinationTransferFunctionParams"), 0, 100);
    glUniform1f(u("maxTonemappingLuminance"), 100);
    glUniform1f(u("maxDestinationLuminance"), 100);
    glUniform1f(u("saturation"), 1);
    glUniform4f(u("modulation"), 1, 1, 1, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, input.data());
    glDrawArrays(GL_TRIANGLES, 0, 3);
    Image output;
    glReadPixels(0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, output.data());
    check(glGetError() == GL_NO_ERROR, "GL error");
    return output;
}

int main(int argc, char **argv)
{
    check(argc == 2 || argc == 3, "Usage: shader-test KWIN_SRC/opengl [baseline.frag]");
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    check(eglInitialize(display, nullptr, nullptr), "EGL init failed. Set EGL_PLATFORM=surfaceless");
    const EGLint attrs[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                            EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint count;
    check(eglChooseConfig(display, attrs, &config, 1, &count) && count, "No RGBA8 config");
    const EGLint dims[] = {EGL_WIDTH, size, EGL_HEIGHT, size, EGL_NONE};
    const EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    auto surface = eglCreatePbufferSurface(display, config, dims);
    auto context = eglCreateContext(display, config, EGL_NO_CONTEXT, version);
    check(eglMakeCurrent(display, surface, surface, context), "GLES 3 context failed");
    std::cout << glGetString(GL_RENDERER) << " / " << glGetString(GL_VERSION) << '\n';
    glDisable(GL_DITHER);
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    const auto p = program("shaders/bloom.frag", argv[1]);
    Image input;
    input.fill(black);
    input[centre] = red;
    input[0] = white;
    input[1] = {128, 128, 128, 255};
    input[2] = {0, 128, 0, 128};
    input[3] = {0, 0, 0, 0};
    check(render(p, input, 1) == input, "Original changed");
    auto mask = render(p, input, 2);
    check(mask[centre] == white && mask[0] == black && mask[1] == black, "Chromatic mask");
    check(render(p, input, 2, 0)[0] == white, "All mask");
    check(mask[2] == Pixel{128, 128, 128, 128}, "Chromatic coverage");
    auto include = render(p, input, 2, 2);
    auto exclude = render(p, input, 2, 3);
    check(include[centre] == white && include[2] == Pixel{0, 0, 0, 128}
          && exclude[centre] == black && exclude[0] == white, "Palette");
    auto emission = render(p, input, 3);
    check(emission[centre] == red && emission[2] == input[2] && emission[0] == black, "Emission");
    auto inner = render(p, input, 4);
    auto outer = render(p, input, 5);
    check(inner[centre+1][0] && !inner[centre+6][0] && !outer[centre+1][0] && outer[centre+6][0], "Ring separation");
    check(render(p, input, 5, 1, 1, 0)[centre+6] == black, "Disabled outer ring");
    auto glow = render(p, input, 6);
    auto normal = render(p, input, 0);
    check(glow[centre] == black && normal[centre] == red && normal[3] == input[3], "Core or alpha");
    check(glow[centre+6] == normal[centre+6] && glow[centre+6][0] && !glow[centre+6][1] && !glow[centre+6][2], "Red light on black");
    std::cout << "Red values at offsets 0..7 in GlowOnly:";
    for (int i = 0; i <= 7; ++i) std::cout << ' ' << int(glow[centre+i][0]);
    std::cout << '\n';
    input.fill({80, 0, 0, 255});
    check(render(p, input, 0) == input, "Uniform region brightened");
    if (argc == 3) {
        const auto baseline = program(argv[2], argv[1]);
        for (int i = 0; i < size * size; ++i)
            input[i] = {GLubyte(i % 128), GLubyte(i * 7 % 128), GLubyte(i * 31 % 128), GLubyte(128 + i % 128)};
        for (int mode = 0; mode < 4; ++mode)
            for (int preserve = 0; preserve < 2; ++preserve)
                check(render(p, input, 0, mode, preserve) == render(baseline, input, 0, mode, preserve), "Normal differs from baseline");
        std::cout << "Normal matches baseline in 8 comparisons\n";
    }
    std::cout << "Shader checks passed\n";
}
