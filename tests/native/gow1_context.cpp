// Own platform probe. The upstream GS context is compiled unchanged, privately.
// No game data, renderer implementation or translated game code belongs here.
#include "gs_gl.h"
#include <cstdio>
#include <utility>
#ifdef __APPLE__
#define GL_SILENCE_DEPRECATION
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#endif

int main()
{
    GSGL::Context context;
    std::string error;
    const bool available = context.Create(error);
    std::printf("context_available=%s\ncontext_error=%s\n",
                available ? "true" : "false", error.c_str());
#ifdef __APPLE__
    CGLPixelFormatAttribute attributes[] = {
        kCGLPFAOpenGLProfile, (CGLPixelFormatAttribute)kCGLOGLPVersion_3_2_Core,
        kCGLPFAAccelerated, (CGLPixelFormatAttribute)0};
    CGLPixelFormatObj format = nullptr;
    GLint count = 0;
    CGLError result = CGLChoosePixelFormat(attributes, &format, &count);
    CGLContextObj host = nullptr;
    if (result == kCGLNoError && format)
        result = CGLCreateContext(format, nullptr, &host);
    if (format)
        CGLDestroyPixelFormat(format);
    std::printf("host_context_error=%d\n", result);
    if (result == kCGLNoError && host)
    {
        result = CGLSetCurrentContext(host);
        if (result == kCGLNoError)
        {
            for (const auto pair : {
                     std::pair{"renderer", GL_RENDERER},
                     std::pair{"opengl", GL_VERSION},
                     std::pair{"glsl", GL_SHADING_LANGUAGE_VERSION}})
            {
                const auto *value = glGetString(pair.second);
                std::printf("%s=%s\n", pair.first,
                            value ? reinterpret_cast<const char *>(value) : "unavailable");
            }
        }
        CGLSetCurrentContext(nullptr);
        CGLDestroyContext(host);
    }
#endif
    // Running the diagnostic is distinct from availability of the game runtime.
    // Rust reports the result and returns a failing platform gate when unavailable.
    return 0;
}
