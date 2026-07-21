# Case ImportMemoryWin32HandleEXT unsupported #1143

This repository contains two small Windows repro programs for `GL_EXT_memory_object` and `GL_EXT_memory_object_win32`.

## Programs

### Repro A
`repro_a.cpp` is an OpenGL-only exposure test. It creates a hidden OpenGL context, enumerates extension strings, and verifies that the relevant entry points are resolved by the loader.

Use this repro to answer: _Does the OpenGL driver/context expose the required extensions and function pointers?_

This program does **not** validate external memory import behavior.

### Repro B
`repro.cpp` is a minimal D3D11-to-OpenGL interop test. It creates a shared D3D11 texture, obtains a Win32 shared handle, creates a GL memory object, and calls `glImportMemoryWin32HandleEXT(..., GL_HANDLE_TYPE_D3D11_IMAGE_EXT, ...)`.

Use this repro to answer: _Can the advertised OpenGL implementation actually accept a D3D11 shared image handle through the Win32 memory-object import path?_

This program validates API-path acceptance only. A successful import call does **not** by itself prove end-to-end rendering correctness.

## Dependencies

- Windows
- Microsoft Visual C++ toolchain (`cl`)
- [GLFW](https://www.glfw.org/) headers and libraries
- [GLEW](https://glew.sourceforge.net/) headers and libraries
- System OpenGL library (`opengl32.lib`)
- For Repro B only: Direct3D 11 / DXGI SDK libraries (`d3d11.lib`, `dxgi.lib`)

## Build

Adjust include and library paths to match your local environment.

### Repro A

```bat
cl /EHsc /MD repro_a.cpp ^
  /I"C:\path\to\glfw\include" ^
  /I"C:\path\to\glew\include" ^
  /DWIN32 /D_WINDOWS /DGLFW_DLL ^
  /link ^
  /LIBPATH:"C:\path\to\glfw\lib-vc2022" ^
  /LIBPATH:"C:\path\to\glew\lib\Release\x64" ^
  opengl32.lib user32.lib gdi32.lib shell32.lib glfw3dll.lib glew32.lib
```

### Repro B

```bat
cl /EHsc /MD repro.cpp ^
  /I"C:\path\to\glfw\include" ^
  /I"C:\path\to\glew\include" ^
  /DWIN32 /D_WINDOWS /DGLFW_DLL ^
  /link ^
  /LIBPATH:"C:\path\to\glfw\lib-vc2022" ^
  /LIBPATH:"C:\path\to\glew\lib\Release\x64" ^
  opengl32.lib user32.lib gdi32.lib shell32.lib glfw3dll.lib glew32.lib d3d11.lib dxgi.lib
```

## Expected behavior

### Repro A

Typical outcomes:

- `RESULT: PASS` — extension strings are exposed and the queried entry points are non-null.
- `RESULT: SKIP` — required extensions are not exposed by the current GL driver/context.
- `RESULT: FAIL` — extension strings are present, but one or more function pointers are null.

### Repro B

Typical outcomes:

- `RESULT: Import call accepted by the GL driver.`
- `RESULT: Import call rejected with GL_INVALID_ENUM.`
- `RESULT: Import call failed with GL error 0x....`

## Notes

- Repro A is useful for loader/extension exposure triage.
- Repro B is useful for validating whether the exposed extension path is actually callable with a real D3D11 shared handle.
