# libunimacro

`libunimacro` 是一个使用 C99 编写的 computer-use 库，目标平台为
Windows、Linux（X11 和 Wayland）、macOS 与 FreeBSD。它提供鼠标移动、
按键和滚轮控制，以及对当前按键状态的非阻塞轮询。

[English](../README.md)

## 构建

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build
```

## 在其他 CMake 项目中使用

```cmake
cmake_minimum_required(VERSION 3.16)
project(my_app LANGUAGES C)

add_subdirectory(external/libunimacro)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE umacro::umacro)
```

将 `external/libunimacro` 替换为你存放库源码的实际路径。
`umacro::umacro` target 会传递公共头文件目录和平台链接依赖，因此
源文件可以直接包含 `<umacro/mouse.h>` 和 `<umacro/key.h>`。使用项目
必须启用C语言。本项目在启用 `BUILD_TESTING` 时（默认启用）会添加 API
测试程序。只有在你希望关闭整个 CMake 构建中的 CTest 测试时，才设置
`-DBUILD_TESTING=OFF`。

调用API前使用 `umacro_init()` 初始化，使用结束后 `umacro_shutdown()` 释放。
示例参见 [`../example/basic.c`](../example/basic.c)。

## 单头文件用法

生成好的单头文件位于
[`../single_include/umacro.h`](../single_include/umacro.h)。
`#define UMACRO_IMPLEMENTATION` 以包含函数实现（全部代码必须有且仅有一个实现）


GitHub Actions 会检查提交的单头文件是否与源码一致，把它作为 workflow artifact 发布，并在
GitHub Release 上附带 `umacro.h`；每次推送到 `main` 都会在所有跨平台检查通过后创建一个 tag 为
`main-<sha>` 的预发布版本并附上该文件。你也可以通过 `python3 scripts/amalgamate.py` 自行生成。
Linux/FreeBSD 使用单头文件时，定义 `UMACRO_USE_X11` 并链接 X11/XTEST 即可启用 X11 后端；
定义 `UMACRO_USE_LIBEI` 并链接 `libei-1.0`/`liboeffis-1.0` 即可启用 Wayland libei 后端。手动编译时，
Linux/FreeBSD 需要链接 `-lm`；macOS 需要 CoreFoundation、CoreGraphics 和 ApplicationServices framework。
CMake target 会自动传递平台所需的链接依赖。

Linux 和 FreeBSD 上，CMake 在检测到 X11/XTEST 时启用 X11 后端；运行时非 Wayland 且设置了
`DISPLAY` 的会话会优先走 X11。要启用 X11 后端，请安装包含 XTEST 的 X11 开发文件。
Wayland 会话在检测到 `libei-1.0` 和 `liboeffis-1.0` 时通过 XDG Desktop Portal RemoteDesktop 使用 libei。
该方式需要 portal 会话和用户授权；`LIBEI_SOCKET` 可用于直接 EIS 测试。实际鼠标和键盘能力取决于
合成器，libei sender 模式不能查询真实按键状态。

## 注意事项

配置时启用示例即可构建可运行的示例程序：

```sh
cmake -S . -B build -DUMACRO_BUILD_EXAMPLES=ON
cmake --build build --target umacro_example
```

示例运行时会移动鼠标并点击鼠标按键。macOS 上，如果尚未获得辅助功能权限，
初始化时会请求系统显示授权提示。请在 `系统设置 > 隐私与安全性 >
设备控制和数据访问` 中授权调用应用；如果从 Terminal 启动，Terminal
本身也可能需要授权。授予权限后请重新启动应用。

## API

详细说明请参阅[英文 API 文档](./api.md)或
[简体中文 API 文档](./api.zh-CN.md)。

鼠标接口： `<umacro/mouse.h>`
键盘接口：`<umacro/key.h>`
使用 `umacro_init()` `umacro_shutdown()` 初始化和释放
不要求调用方释放库自行分配的对象或资源。

鼠标坐标移动单位为px，
`(0, 0)` 位于主显示器左上角。
右方、下方为正方向
时间单位均为ms

`umacro_status` 为操作的状态 你需要判断它捕捉错误

库的后端状态是进程级共享的。调用方应串行化并发操作，不要在其他线程仍在
调用库函数时执行 `umacro_shutdown()`。

## 多设备说明

当前 API 不提供选择具体物理键盘或鼠标的接口。按键状态查询针对当前桌面
会话，鼠标操作由平台当前使用的输入后端发送。