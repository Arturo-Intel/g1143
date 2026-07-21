// repro.cpp
// Minimal Windows repro for GL_EXT_memory_object_win32 / glImportMemoryWin32HandleEXT
//
// Build example:
// cl /EHsc /MD repro.cpp /I"C:\_dev\_opengl\glfw\include" /I"C:\_dev\_opengl\glew\include" /DWIN32 /D_WINDOWS /DGLFW_DLL /link /LIBPATH:"C:\_dev\_opengl\glfw\lib-vc2022" /LIBPATH:"C:\_dev\_opengl\glew\lib\Release\x64" opengl32.lib user32.lib gdi32.lib shell32.lib glfw3dll.lib glew32.lib d3d11.lib dxgi.lib

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <d3d11.h>
#include <dxgi1_2.h>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

#ifndef GL_HANDLE_TYPE_D3D11_IMAGE_EXT
#define GL_HANDLE_TYPE_D3D11_IMAGE_EXT 0x958B
#endif

#ifndef GL_DEDICATED_MEMORY_OBJECT_EXT
#define GL_DEDICATED_MEMORY_OBJECT_EXT 0x9581
#endif

#ifndef GL_TEXTURE_TILING_EXT
#define GL_TEXTURE_TILING_EXT 0x9580
#endif

#ifndef GL_OPTIMAL_TILING_EXT
#define GL_OPTIMAL_TILING_EXT 0x9584
#endif

static bool HasExtensionIndexed(const char* target) {
    GLint count = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);

    for (GLint i = 0; i < count; ++i) {
        const char* ext = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, i));
        if (ext && std::strcmp(ext, target) == 0) {
            return true;
        }
    }
    return false;
}

static void PrintBasicGlInfo() {
    const char* vendor   = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const char* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const char* version  = reinterpret_cast<const char*>(glGetString(GL_VERSION));

    std::printf("GL_VENDOR   = %s\n", vendor ? vendor : "(null)");
    std::printf("GL_RENDERER = %s\n", renderer ? renderer : "(null)");
    std::printf("GL_VERSION  = %s\n", version ? version : "(null)");
}

static void PrintRelevantExtensions() {
    bool extMemoryObject = HasExtensionIndexed("GL_EXT_memory_object");
    bool extMemoryObjectWin32 = HasExtensionIndexed("GL_EXT_memory_object_win32");

    std::printf("GL_EXT_memory_object       = %s\n", extMemoryObject ? "yes" : "no");
    std::printf("GL_EXT_memory_object_win32 = %s\n", extMemoryObjectWin32 ? "yes" : "no");

    std::printf("GLEW_EXT_memory_object       = %s\n", GLEW_EXT_memory_object ? "yes" : "no");
    std::printf("GLEW_EXT_memory_object_win32 = %s\n", GLEW_EXT_memory_object_win32 ? "yes" : "no");

    std::printf("glCreateMemoryObjectsEXT      = %p\n", (void*)glCreateMemoryObjectsEXT);
    std::printf("glDeleteMemoryObjectsEXT      = %p\n", (void*)glDeleteMemoryObjectsEXT);
    std::printf("glMemoryObjectParameterivEXT  = %p\n", (void*)glMemoryObjectParameterivEXT);
    std::printf("glImportMemoryWin32HandleEXT  = %p\n", (void*)glImportMemoryWin32HandleEXT);
}

static bool CreateHiddenGlContext(GLFWwindow** outWindow) {
    if (!glfwInit()) {
        std::printf("glfwInit failed\n");
        return false;
    }

    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

    GLFWwindow* win = glfwCreateWindow(320, 240, "g1143", nullptr, nullptr);
    if (!win) {
        std::printf("glfwCreateWindow failed\n");
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(win);

    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        std::printf("glewInit failed: %s\n", glewGetErrorString(glewErr));
        glfwDestroyWindow(win);
        glfwTerminate();
        return false;
    }

    // Clear the harmless GL_INVALID_ENUM that some GLEW setups may trigger during init.
    while (glGetError() != GL_NO_ERROR) {}

    *outWindow = win;
    return true;
}

static bool CreateSharedD3D11Texture(
    ID3D11Device** outDevice,
    ID3D11DeviceContext** outContext,
    ID3D11Texture2D** outTexture,
    HANDLE* outSharedHandle,
    UINT width,
    UINT height)
{
    *outDevice = nullptr;
    *outContext = nullptr;
    *outTexture = nullptr;
    *outSharedHandle = nullptr;

    D3D_FEATURE_LEVEL featureLevel{};
    HRESULT hr = D3D11CreateDevice(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        outDevice,
        &featureLevel,
        outContext
    );

    if (FAILED(hr)) {
        std::printf("D3D11CreateDevice failed: 0x%08lx\n", (unsigned long)hr);
        return false;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    desc.CPUAccessFlags = 0;
    desc.MiscFlags = D3D11_RESOURCE_MISC_SHARED | D3D11_RESOURCE_MISC_SHARED_NTHANDLE;

    hr = (*outDevice)->CreateTexture2D(&desc, nullptr, outTexture);
    if (FAILED(hr)) {
        std::printf("CreateTexture2D failed: 0x%08lx\n", (unsigned long)hr);
        (*outContext)->Release();
        (*outDevice)->Release();
        *outContext = nullptr;
        *outDevice = nullptr;
        return false;
    }

    IDXGIResource1* dxgiResource = nullptr;
    hr = (*outTexture)->QueryInterface(__uuidof(IDXGIResource1), reinterpret_cast<void**>(&dxgiResource));
    if (FAILED(hr)) {
        std::printf("QueryInterface(IDXGIResource1) failed: 0x%08lx\n", (unsigned long)hr);
        (*outTexture)->Release();
        (*outContext)->Release();
        (*outDevice)->Release();
        *outTexture = nullptr;
        *outContext = nullptr;
        *outDevice = nullptr;
        return false;
    }

    hr = dxgiResource->CreateSharedHandle(
        nullptr,
        DXGI_SHARED_RESOURCE_READ | DXGI_SHARED_RESOURCE_WRITE,
        nullptr,
        outSharedHandle
    );
    dxgiResource->Release();

    if (FAILED(hr)) {
        std::printf("CreateSharedHandle failed: 0x%08lx\n", (unsigned long)hr);
        (*outTexture)->Release();
        (*outContext)->Release();
        (*outDevice)->Release();
        *outTexture = nullptr;
        *outContext = nullptr;
        *outDevice = nullptr;
        return false;
    }

    return true;
}

int main() {
    GLFWwindow* win = nullptr;
    if (!CreateHiddenGlContext(&win)) {
        return 1;
    }

    PrintBasicGlInfo();
    PrintRelevantExtensions();

    const bool hasExtMemoryObject = HasExtensionIndexed("GL_EXT_memory_object");
    const bool hasExtMemoryObjectWin32 = HasExtensionIndexed("GL_EXT_memory_object_win32");

    if (!hasExtMemoryObject || !hasExtMemoryObjectWin32) {
        std::printf("SKIP: Required GL extensions are not exposed by this OpenGL driver/context.\n");
        std::printf("This result is NOT a valid Intel-specific repro by itself.\n");

        glfwDestroyWindow(win);
        glfwTerminate();
        return 0;
    }

    if (!glCreateMemoryObjectsEXT ||
        !glDeleteMemoryObjectsEXT ||
        !glMemoryObjectParameterivEXT ||
        !glImportMemoryWin32HandleEXT) {
        std::printf("FAIL: Extension strings exist but one or more required GL function pointers are null.\n");
        std::printf("This suggests incomplete loader/driver exposure.\n");

        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    ID3D11Device* d3dDevice = nullptr;
    ID3D11DeviceContext* d3dContext = nullptr;
    ID3D11Texture2D* sharedTexture = nullptr;
    HANDLE sharedHandle = nullptr;

    const UINT width = 256;
    const UINT height = 256;

    if (!CreateSharedD3D11Texture(
            &d3dDevice,
            &d3dContext,
            &sharedTexture,
            &sharedHandle,
            width,
            height)) {
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    GLuint memObj = 0;
    glCreateMemoryObjectsEXT(1, &memObj);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::printf("glCreateMemoryObjectsEXT failed: 0x%04x\n", err);
    }

    GLint dedicated = GL_TRUE;
    glMemoryObjectParameterivEXT(memObj, GL_DEDICATED_MEMORY_OBJECT_EXT, &dedicated);

    err = glGetError();
    if (err != GL_NO_ERROR) {
        std::printf("glMemoryObjectParameterivEXT failed: 0x%04x\n", err);
    }

    // NOTE:
    // Some working reports suggest the import size may need to be larger than width*height*4,
    // but for this repro we intentionally keep the logic simple and focus on whether the API path
    // exists and whether the import call itself is accepted at all.
    const GLuint64 importSize = static_cast<GLuint64>(width) * static_cast<GLuint64>(height) * 4ull;

    glImportMemoryWin32HandleEXT(
        memObj,
        importSize,
        GL_HANDLE_TYPE_D3D11_IMAGE_EXT,
        sharedHandle
    );

    err = glGetError();
    std::printf("glImportMemoryWin32HandleEXT -> 0x%04x\n", err);

    if (err == GL_NO_ERROR) {
        std::printf("RESULT: Import call accepted by the GL driver.\n");
        std::printf("This does not guarantee full rendering correctness, but the API path is present.\n");
    } else if (err == GL_INVALID_ENUM) {
        std::printf("RESULT: Import call rejected with GL_INVALID_ENUM.\n");
        std::printf("If the extension was truly exposed above, this is strong evidence of a driver support issue.\n");
    } else {
        std::printf("RESULT: Import call failed with GL error 0x%04x.\n", err);
    }

    if (memObj) {
        glDeleteMemoryObjectsEXT(1, &memObj);
    }

    if (sharedHandle) {
        CloseHandle(sharedHandle);
    }
    if (sharedTexture) {
        sharedTexture->Release();
    }
    if (d3dContext) {
        d3dContext->Release();
    }
    if (d3dDevice) {
        d3dDevice->Release();
    }

    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}