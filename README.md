# libunimacro

`libunimacro` is a C99 computer-use library for Windows, Linux (X11 and Wayland),
macOS, and FreeBSD. It provides mouse movement, buttons and wheel control, and
non-blocking polling of currently held keys.

[中文版](./doc/README.ZH-CN.md)

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

## Use from another CMake project

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_app LANGUAGES C)

add_subdirectory(external/libunimacro)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE umacro::umacro)
```

Replace `external/libunimacro` with the path where you keep the library source.
The `umacro::umacro` target passes along the public include directory and
platform link dependencies, so source files can include `<umacro/mouse.h>` and
`<umacro/key.h>` directly. Your project has to enable C. This project adds the
API test executables when `BUILD_TESTING` is enabled (the default); set
`-DBUILD_TESTING=OFF` only if you want to turn off CTest tests for the whole
CMake build.

Call `umacro_init()` before using the API and `umacro_shutdown()` when you're
done. See [`example/basic.c`](./example/basic.c) for an example.

## Single-header use

The generated single header is at
[`single_include/umacro.h`](./single_include/umacro.h). Define
`UMACRO_IMPLEMENTATION` before including it, in exactly one translation unit:

```c
#define UMACRO_IMPLEMENTATION
#include "umacro.h"
```

Include the header without the macro everywhere else. You can also regenerate it
with `python3 scripts/amalgamate.py`. GitHub Actions checks that the committed
header matches the sources, publishes it as a workflow artifact, and attaches it
as `umacro.h` to GitHub Releases; each push to `main` creates a pre-release tagged
`main-<sha>` with the header attached once all cross-platform checks pass. On
Linux/FreeBSD, define `UMACRO_USE_X11` in the implementation translation unit
and link X11/XTEST to enable the X11 backend. Define `UMACRO_USE_LIBEI` and link
`libei-1.0`/`liboeffis-1.0` to enable the Wayland libei backend. When compiling
by hand, link `-lm` on Linux/FreeBSD; macOS also needs the CoreFoundation,
CoreGraphics, and ApplicationServices frameworks. The CMake target handles these
platform link dependencies for you.

On Linux and FreeBSD, CMake enables the X11 backend when X11/XTEST is available;
at runtime, a non-Wayland session with `DISPLAY` set picks X11 first. Install
the X11 development files including XTEST to enable it. Wayland sessions use
libei through XDG Desktop Portal RemoteDesktop when `libei-1.0` and
`liboeffis-1.0` are detected; that needs a portal session and user
authorization, and `LIBEI_SOCKET` can be used for direct EIS testing. What mouse
and keyboard features actually work depends on the compositor, and libei sender
mode can't read real key state.

## Notes

Build the runnable example by enabling it at configure time:

```sh
cmake -S . -B build -DUMACRO_BUILD_EXAMPLES=ON
cmake --build build --target umacro_example
```

Running the example moves the mouse and clicks a button. On macOS,
initialization asks for Accessibility permission if it hasn't been granted yet.
Allow the calling app in `System Settings > Privacy & Security > Device Control
and Data Access`; if you launch it from Terminal, Terminal may need permission
too. Restart the app after granting permission.

## API

See the [English API docs](./doc/api.md) or
[简体中文 API 文档](./doc/api.zh-CN.md).

Mouse API: `<umacro/mouse.h>`
Keyboard API: `<umacro/key.h>`
Use `umacro_init()` and `umacro_shutdown()` to initialize and release. You
don't need to free any objects or resources the library allocates.

Mouse coordinates are in pixels, with `(0, 0)` at the primary display's
top-left; right and down are positive. Time values are in milliseconds.

`umacro_status` reports the result of each operation; check it to catch errors.

Backend state is shared process-wide. Serialize concurrent calls, and don't call
`umacro_shutdown()` while another thread is still using the library.

## Multi-device behavior

The API doesn't let you choose a specific physical keyboard or mouse. Key-state
queries cover the current desktop session, and mouse actions go through the
input backend the platform is currently using.
