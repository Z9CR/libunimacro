# libunimacro API 参考

本文档对应 `include/umacro/` 下的公共头文件。库用 ISO C99 编写，提供 C ABI；
公共接口不需要调用方创建对象或分配库内存。

[English](./api.md)

## 头文件与链接

- `<umacro/common.h>`：状态类型和库生命周期函数。
- `<umacro/mouse.h>`：鼠标按键、滚轮方向及鼠标控制函数。
- `<umacro/key.h>`：按键枚举和按键状态查询。

一般直接包含 `mouse.h` 和/或 `key.h` 就行，它们会带上 `common.h`。
所有公共声明都带 `extern "C"`，可以从 C++ 调用，但库本身按 C99 编译。

## 基本概念

### 初始化和资源生命周期

调用任何鼠标或键盘操作之前，必须先成功调用 `umacro_init()`。初始化成功后，
库会保留后端需要的操作系统句柄或连接。用完后调用 `umacro_shutdown()` 关闭。
库不会返回需要调用方释放的对象、缓冲区或句柄。

已经初始化时再调用 `umacro_init()` 会直接成功，不会重复申请资源。
`umacro_shutdown()` 也可以重复调用。关闭之后，下次使用前要重新初始化。

库的状态是进程级共享的，不支持同时管理多个独立实例。调用方需要自己保证
并发 API 调用是串行的；不要在其他线程还在调用库函数时执行 `umacro_shutdown()`。

### 状态返回值

除 `umacro_shutdown()` 外，所有公共操作都返回 `umacro_status`：

| 值 | 含义 |
| --- | --- |
| `UMACRO_STATUS_OK` | 操作成功。 |
| `UMACRO_STATUS_ERROR` | 后端或操作系统操作失败，比如连不上显示服务器、发送输入失败等。 |
| `UMACRO_STATUS_NOT_INITIALIZED` | 还没成功调用 `umacro_init()`，或者已经调用了 `umacro_shutdown()`。 |
| `UMACRO_STATUS_INVALID_ARGUMENT` | 参数不合法，比如空指针、无效的按钮、方向或按键，或者角度/滚轮量不是有限数。 |
| `UMACRO_STATUS_NOT_SUPPORTED` | 当前后端无法查询这个按键，或者不支持该操作。 |

记得检查返回值，别把失败当成成功。按键查询的输出参数 `pressed` 只有在返回
`UMACRO_STATUS_OK` 时才有意义。

### 鼠标坐标和移动

绝对坐标的单位是像素，原点在屏幕左上角，X 向右为正，Y 向下为正。
`umacro_mouse_move_to()` 用的是主显示器坐标。实际边界和坐标映射由操作系统
和后端决定；libei 的绝对指针设备用合成器给出的区域，超出范围会被裁到边界内。

相对移动的角度单位是度，从向右（0°）开始顺时针增加：90° 向下，180° 向左，
270° 向上。距离单位是像素，传负数会往反方向移动。

平滑移动大约每 4 毫秒发一步。它是同步调用：函数返回时所有步骤都已经发完，
或者在某一步出错返回。`time_ms == 0` 表示立即移动；非零但不足一步的时长
也至少会发一步。

### 按键查询语义

键盘 API 只能轮询当前有哪些键按着，不提供按下/松开事件流、事件历史、键盘注入
或指定设备的功能。`umacro_key_get_pressed()` 一次只返回一个当前按下的键；
同时按着多个键时，返回哪一个取决于平台后端的扫描顺序。

`umacro_key` 的数值尽量和 GLFW 保持一致，方便跨平台复用同一套按键标识。
它表示逻辑按键，不是输入的字符；键盘布局、修饰键和平台映射都可能影响部分
标点或特殊键的检测。后端映射不了的按键可能返回 `UMACRO_STATUS_NOT_SUPPORTED`。

## 公共类型

公共头文件里没有 `struct` 类型，数据类型全部是枚举。

### `umacro_status`

所有返回状态的函数都用它，各个值的含义见“状态返回值”。

### `umacro_mouse_button`

鼠标按键函数接受的按钮标识：

| 常量 | 含义 |
| --- | --- |
| `UMACRO_MOUSE_LEFT` | 左键。 |
| `UMACRO_MOUSE_RIGHT` | 右键。 |
| `UMACRO_MOUSE_MIDDLE` | 中键（滚轮按下）。 |
| `UMACRO_MOUSE_X1` | 侧键 1，一般是后退键。 |
| `UMACRO_MOUSE_X2` | 侧键 2，一般是前进键。 |

### `umacro_wheel_direction`

滚轮函数接受的滚动方向：

| 常量 | 含义 |
| --- | --- |
| `UMACRO_WHEEL_UP` | 向上滚。 |
| `UMACRO_WHEEL_DOWN` | 向下滚。 |

滚轮量必须是 0 到 `UMACRO_MAX_WHEEL_NOTCHES`（1000）之间的有限数。
四舍五入后为 0 的正数会被当成一个刻度；其他值按最近的整数取整。

### `umacro_key`

按键查询函数接受的跨平台逻辑按键标识：

| 常量 | 含义 |
| --- | --- |
| `UMACRO_KEY_NONE` | 没有检测到按下的键；只会作为 `get_pressed` 的输出出现，不能拿来查询。 |
| `UMACRO_KEY_SPACE` | 空格。 |
| `UMACRO_KEY_APOSTROPHE`、`COMMA`、`MINUS`、`PERIOD`、`SLASH` | 撇号、逗号、减号、句点、斜线。能否检测取决于键盘布局和后端映射。 |
| `UMACRO_KEY_0` … `UMACRO_KEY_9` | 主键区数字键。 |
| `UMACRO_KEY_SEMICOLON`、`EQUAL`、`LEFT_BRACKET`、`BACKSLASH`、`RIGHT_BRACKET`、`GRAVE` | 分号、等号、左右方括号、反斜线、重音符号。具体映射可能因布局不同而变化。 |
| `UMACRO_KEY_A` … `UMACRO_KEY_Z` | 字母键。 |
| `UMACRO_KEY_ESCAPE`、`ENTER`、`TAB`、`BACKSPACE` | Esc、回车、Tab、退格。 |
| `UMACRO_KEY_INSERT`、`DELETE` | Insert、Delete。macOS 上标着 Delete 的键通常是退格，前向删除对应 `UMACRO_KEY_DELETE`。 |
| `UMACRO_KEY_RIGHT`、`LEFT`、`DOWN`、`UP` | 方向键。 |
| `UMACRO_KEY_PAGE_UP`、`PAGE_DOWN`、`HOME`、`END` | 翻页和光标导航键。 |
| `UMACRO_KEY_CAPS_LOCK`、`SCROLL_LOCK`、`NUM_LOCK`、`PRINT_SCREEN`、`PAUSE` | 锁定及系统键。有些键盘上没有对应的实体键。 |
| `UMACRO_KEY_F1` … `UMACRO_KEY_F12` | F1 到 F12。 |
| `UMACRO_KEY_KP_0` … `UMACRO_KEY_KP_9` | 小键盘数字 0 到 9。 |
| `UMACRO_KEY_KP_DECIMAL`、`KP_DIVIDE`、`KP_MULTIPLY`、`KP_SUBTRACT`、`KP_ADD` | 小键盘的小数点、除、乘、减、加。 |
| `UMACRO_KEY_KP_ENTER`、`KP_EQUAL` | 小键盘回车和等号。有些平台会把小键盘回车和普通回车映射成同一个系统按键。 |
| `UMACRO_KEY_LEFT_SHIFT`、`LEFT_CONTROL`、`LEFT_ALT`、`LEFT_SUPER` | 左侧 Shift、Control、Alt/Option、Super/Command/Windows 键。 |
| `UMACRO_KEY_RIGHT_SHIFT`、`RIGHT_CONTROL`、`RIGHT_ALT`、`RIGHT_SUPER` | 右侧 Shift、Control、Alt/Option、Super/Command/Windows 键。 |
| `UMACRO_KEY_MENU` | 键盘菜单/应用键；不是所有平台都能映射。 |

枚举常量都带 `UMACRO_KEY_` 前缀，表格里有些地方为了排版省略了前缀。

## 生命周期函数

### `umacro_status umacro_init(void)`

初始化当前平台的鼠标和键盘后端。

- 成功：返回 `UMACRO_STATUS_OK`，之后可以调用鼠标和键盘函数。
- 失败：返回后端的错误。失败时库仍处于未初始化状态；Linux/FreeBSD 上没有可用
  后端时返回 `UMACRO_STATUS_NOT_SUPPORTED`。解决权限或会话问题后可以再试一次。
- macOS：如果进程还没有辅助功能权限，初始化时会触发系统的授权提示；
  用户授权后一般要重启应用再初始化。

Linux 和 FreeBSD 的 Wayland 后端在 libei 和 liboeffis 可用时，通过
XDG Desktop Portal RemoteDesktop 使用 libei。这种方式需要合成器支持，也需要
用户授权。Linux/FreeBSD 的 X11 后端需要可用的 `DISPLAY` 和 XTEST。
libei sender 模式不支持读取按键状态。

### `void umacro_shutdown(void)`

关闭初始化时打开的系统句柄和连接。没初始化过或者重复调用都没问题。
不返回状态；调用前要保证没有其他线程还在调用库里的函数。

## 鼠标函数

### `umacro_status umacro_mouse_move_to(int32_t x, int32_t y, uint32_t time_ms)`

把鼠标移到屏幕坐标 `(x, y)`。

- `x`、`y`：目标屏幕坐标，单位像素。
- `time_ms`：移动时长，单位毫秒。0 表示立即移动，非零值表示平滑移动。
- 返回：`OK`、`NOT_INITIALIZED` 或后端的错误状态。

示例：

```c
umacro_mouse_move_to(500, 300, 250);
```

### `umacro_status umacro_mouse_translate(double angle_degrees, int32_t distance, uint32_t time_ms)`

从当前鼠标位置做相对移动。

- `angle_degrees`：角度（度），0° 向右、90° 向下，顺时针为正；必须是有限值。
- `distance`：移动距离（像素），负数表示反向。
- `time_ms`：移动时长，含义和 `umacro_mouse_move_to()` 一样。
- 返回：角度无效或算出的位移超出 `int32_t` 范围时返回 `INVALID_ARGUMENT`；
  否则返回后端的执行状态。

### `umacro_status umacro_mouse_click(umacro_mouse_button button)`

对指定按键按一下再松开。

- `button`：合法的 `umacro_mouse_button` 值。
- 返回：初始化状态、参数错误或后端状态。

如果后端报告按下失败，就不会再发松开；如果按下成功但松开失败，函数会返回
松开阶段的错误状态。

### `umacro_status umacro_mouse_press(umacro_mouse_button button)`

按下指定按键并保持按着，直到调用 `umacro_mouse_release()`。

别忘了解除，按键一直按着可能会影响桌面交互。

### `umacro_status umacro_mouse_release(umacro_mouse_button button)`

松开指定按键。

`umacro_mouse_press()` 和 `umacro_mouse_release()` 接受 `UMACRO_MOUSE_LEFT`、
`RIGHT`、`MIDDLE`、`X1`、`X2`。超出枚举范围的值返回 `UMACRO_STATUS_INVALID_ARGUMENT`。

### `umacro_status umacro_mouse_wheel(umacro_wheel_direction direction, double notches)`

滚动鼠标滚轮。

- `direction`：`UMACRO_WHEEL_UP` 或 `UMACRO_WHEEL_DOWN`。
- `notches`：滚轮刻度数，0 到 `UMACRO_MAX_WHEEL_NOTCHES`（1000）之间的有限数。
  0 表示不发事件；大于 0 但四舍五入为 0 的值至少发一个刻度，其他值按最近
  整数取整。
- 返回：方向或数值不合法时返回 `INVALID_ARGUMENT`，否则返回后端的执行状态。

## 键盘函数

### `umacro_status umacro_key_get_pressed(umacro_key *key)`

查询当前按着的一个键。

- `key`：必填，不能是空指针。
- 成功但没有检测到按键时，写入 `UMACRO_KEY_NONE`。
- 同时按着多个键时只返回其中一个，选择顺序由后端决定。
- 返回：参数错误、未初始化状态或后端的查询状态。

### `umacro_status umacro_key_is_pressed(umacro_key key, int *pressed)`

查询指定按键当前是否按着。

- `key`：`umacro_key` 中合法的值，不能是 `UMACRO_KEY_NONE`。
- `pressed`：必填，不能是空指针。成功时写入 `1`（按着）或 `0`（没按）。
- 返回：输入无效时返回 `INVALID_ARGUMENT`；后端映射不了该按键时可能返回
  `NOT_SUPPORTED`；否则返回实际的查询状态。

## 平台注意事项

- **Windows**：通过 Windows 系统输入 API 完成鼠标移动、按键和按键状态读取。
- **Linux/X11**：有 X11/XTEST 时，通过 X Server 发送鼠标输入并从 X Server
  查询按键状态。需要可用的 `DISPLAY` 和相应的 X11 权限。
- **Linux/Wayland**：通过 libei 和 XDG Desktop Portal RemoteDesktop 发送鼠标、
  滚轮和键盘输入。需要合成器支持及用户授权；sender 模式不支持读取按键状态。
- **macOS**：通过 CoreGraphics 发送鼠标输入和查询按键，调用应用需要辅助功能
  （Accessibility）授权。
- **FreeBSD**：X11 会话走 X11/XTEST，Wayland 会话在 libei/liboeffis 可用时
  走 libei。不再使用 Linux 风格的 FreeBSD 原生 evdev/uinput ABI。

权限和桌面环境的限制由操作系统控制；初始化成功不代表之后会话不会断开、
权限不会被撤销。
