// repro_a.cpp
// Minimal OpenGL-only repro for GL_EXT_memory_object / GL_EXT_memory_object_win32
//
// Purpose:
//   - Create a hidden OpenGL context
//   - Print basic GL info
//   - Check whether the extension strings are exposed
//   - Check whether the relevant GL entry points are non-null
//
// This only tests extension/loader exposure on the OpenGL side.
//
// Build example:
// cl /EHsc /MD repro_a.cpp /I"C:\_dev\_opengl\glfw\include" /I"C:\_dev\_opengl\glew\include" /DWIN32 /D_WINDOWS /DGLFW_DLL /link /LIBPATH:"C:\_dev\_opengl\glfw\lib-vc2022" /LIBPATH:"C:\_dev\_opengl\glew\lib\Release\x64" opengl32.lib user32.lib gdi32.lib shell32.lib glfw3dll.lib glew32.lib

#include <windows.h>
#include <cstdio>
#include <cstring>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#pragma comment(lib, "opengl32.lib")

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

    std::printf("GL_VENDOR   = %s\n", vendor   ? vendor   : "(null)");
    std::printf("GL_RENDERER = %s\n", renderer ? renderer : "(null)");
    std::printf("GL_VERSION  = %s\n", version  ? version  : "(null)");
}

static void PrintRelevantExtensions() {
    const bool extMemoryObject      = HasExtensionIndexed("GL_EXT_memory_object");
    const bool extMemoryObjectWin32 = HasExtensionIndexed("GL_EXT_memory_object_win32");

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

    GLFWwindow* win = glfwCreateWindow(320, 240, "repro_a", nullptr, nullptr);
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

    while (glGetError() != GL_NO_ERROR) {
    }

    *outWindow = win;
    return true;
}

int main() {
    GLFWwindow* win = nullptr;
    if (!CreateHiddenGlContext(&win)) {
        return 1;
    }

    PrintBasicGlInfo();
    PrintRelevantExtensions();

    const bool hasExtMemoryObject      = HasExtensionIndexed("GL_EXT_memory_object");
    const bool hasExtMemoryObjectWin32 = HasExtensionIndexed("GL_EXT_memory_object_win32");

    const bool hasAllFunctions =
        (glCreateMemoryObjectsEXT != nullptr) &&
        (glDeleteMemoryObjectsEXT != nullptr) &&
        (glMemoryObjectParameterivEXT != nullptr) &&
        (glImportMemoryWin32HandleEXT != nullptr);

    if (!hasExtMemoryObject || !hasExtMemoryObjectWin32) {
        std::printf("RESULT: SKIP\n");
        std::printf("Required GL extensions are not exposed by this OpenGL driver/context.\n");
        glfwDestroyWindow(win);
        glfwTerminate();
        return 0;
    }

    if (!hasAllFunctions) {
        std::printf("RESULT: FAIL\n");
        std::printf("Extension strings exist, but one or more required GL function pointers are null.\n");
        std::printf("This suggests incomplete loader/driver exposure.\n");
        glfwDestroyWindow(win);
        glfwTerminate();
        return 1;
    }

    std::printf("RESULT: PASS\n");
    std::printf("Required GL extensions are exposed and all queried entry points are non-null.\n");
    std::printf("This confirms loader/extension exposure only; it does not validate interop behavior.\n");

    glfwDestroyWindow(win);
    glfwTerminate();
    return 0;
}