# libunimacro API Reference

This covers the public headers under `include/umacro/`. The library is written
in ISO C99 and exposes a C ABI. The public API doesn't ask callers to create
objects or allocate library-owned memory.

[中文版](./api.zh-CN.md)

## Headers and linking

- `<umacro/common.h>`: status type and library lifecycle functions.
- `<umacro/mouse.h>`: mouse buttons, wheel direction, and mouse controls.
- `<umacro/key.h>`: key enumeration and key-state queries.

Including `mouse.h` and/or `key.h` is usually enough; both include `common.h`.
All public declarations use `extern "C"` guards so they can be called from C++,
while the library itself is compiled as C99.

## Basics

### Initialization and resource lifetime

Call `umacro_init()` successfully before any mouse or keyboard operation. Once
initialized, the library keeps whatever OS handles or connections the backend
needs. Call `umacro_shutdown()` when you're done to close them. The library
never returns objects, buffers, or handles that callers must free.

Calling `umacro_init()` again while already initialized succeeds without
acquiring duplicate resources. `umacro_shutdown()` can be called repeatedly
too. After shutdown, initialize again before using the library.

Library state is shared process-wide; multiple independent instances aren't
supported. Callers should serialize concurrent API calls and must not call
`umacro_shutdown()` while another thread is still using the library.

### Status values

Every public function except `umacro_shutdown()` returns `umacro_status`:

| Value | Meaning |
| --- | --- |
| `UMACRO_STATUS_OK` | The operation succeeded. |
| `UMACRO_STATUS_ERROR` | A backend or OS operation failed, for example couldn't connect to the display server or send input. |
| `UMACRO_STATUS_NOT_INITIALIZED` | `umacro_init()` hasn't succeeded, or `umacro_shutdown()` has been called. |
| `UMACRO_STATUS_INVALID_ARGUMENT` | An argument is invalid, such as a null pointer, a bad button, direction, or key, or a non-finite angle or wheel amount. |
| `UMACRO_STATUS_NOT_SUPPORTED` | The active backend can't query the requested key or doesn't support the operation. |

Check return values; don't treat a failed operation as successful. The
`pressed` output of a key query is only valid when the function returns
`UMACRO_STATUS_OK`.

### Mouse coordinates and movement

Absolute coordinates are in pixels, with `(0, 0)` at the top-left of the screen,
X increasing to the right, and Y increasing downward. `umacro_mouse_move_to()`
uses primary-display coordinates. Actual bounds and coordinate mapping depend on
the OS and backend; the libei absolute-pointer device uses the region the
compositor provides and clamps coordinates to it.

Relative movement angles are in degrees, measured clockwise from rightward:
0° is right, 90° is down, 180° is left, and 270° is up. Distance is in pixels; a
negative distance moves in the opposite direction.

Smooth movement is sent in steps about every 4 ms. It's synchronous: the call
returns after all steps have been sent or an error happens. `time_ms == 0` moves
immediately; a nonzero duration shorter than one step still sends at least one
step.

### Key query semantics

The keyboard API polls which keys are currently held. It doesn't provide
key-down/key-up event streams, event history, keyboard injection, or
per-device selection. `umacro_key_get_pressed()` returns only one currently
held key; when several keys are held, which one you get depends on the backend's
scan order.

`umacro_key` follows GLFW's numbering where practical so the same key IDs work
across platforms. It represents logical keys, not text characters; keyboard
layout, modifiers, and platform mapping can affect detection of some punctuation
and special keys. A backend that can't map a key may return
`UMACRO_STATUS_NOT_SUPPORTED`.

## Public types

The public headers define no `struct` types; all public data types are enums.

### `umacro_status`

Used by every function that returns a status. See [Status values](#status-values)
for the meaning of each constant.

### `umacro_mouse_button`

Button IDs accepted by the mouse-button functions:

| Constant | Meaning |
| --- | --- |
| `UMACRO_MOUSE_LEFT` | Left button. |
| `UMACRO_MOUSE_RIGHT` | Right button. |
| `UMACRO_MOUSE_MIDDLE` | Middle button (wheel click). |
| `UMACRO_MOUSE_X1` | Side button 1, usually Back. |
| `UMACRO_MOUSE_X2` | Side button 2, usually Forward. |

### `umacro_wheel_direction`

Scroll direction accepted by the wheel function:

| Constant | Meaning |
| --- | --- |
| `UMACRO_WHEEL_UP` | Scroll up. |
| `UMACRO_WHEEL_DOWN` | Scroll down. |

Wheel amounts must be finite and between 0 and `UMACRO_MAX_WHEEL_NOTCHES` (1000).
A positive amount that rounds to zero becomes one notch; other values round to
the nearest integer.

### `umacro_key`

Cross-platform logical key IDs accepted by the key-query functions:

| Constant(s) | Meaning |
| --- | --- |
| `UMACRO_KEY_NONE` | No held key was detected. Only appears as a `get_pressed` output; it's not a valid query target. |
| `UMACRO_KEY_SPACE` | Space bar. |
| `UMACRO_KEY_APOSTROPHE`, `COMMA`, `MINUS`, `PERIOD`, `SLASH` | Apostrophe, comma, minus, period, and slash. Detection depends on keyboard layout and backend mapping. |
| `UMACRO_KEY_0` … `UMACRO_KEY_9` | Top-row digit keys. |
| `UMACRO_KEY_SEMICOLON`, `EQUAL`, `LEFT_BRACKET`, `BACKSLASH`, `RIGHT_BRACKET`, `GRAVE` | Semicolon, equals, brackets, backslash, and grave. Physical positions and mappings can vary by layout. |
| `UMACRO_KEY_A` … `UMACRO_KEY_Z` | Letter keys. |
| `UMACRO_KEY_ESCAPE`, `ENTER`, `TAB`, `BACKSPACE` | Escape, Enter, Tab, and Backspace. |
| `UMACRO_KEY_INSERT`, `DELETE` | Insert and Delete. On macOS, the key labeled Delete usually acts as Backspace; forward delete maps to `UMACRO_KEY_DELETE`. |
| `UMACRO_KEY_RIGHT`, `LEFT`, `DOWN`, `UP` | Arrow keys. |
| `UMACRO_KEY_PAGE_UP`, `PAGE_DOWN`, `HOME`, `END` | Page and cursor navigation keys. |
| `UMACRO_KEY_CAPS_LOCK`, `SCROLL_LOCK`, `NUM_LOCK`, `PRINT_SCREEN`, `PAUSE` | Lock and system keys. Some keyboards don't have a matching physical key. |
| `UMACRO_KEY_F1` … `UMACRO_KEY_F12` | Function keys F1 through F12. |
| `UMACRO_KEY_KP_0` … `UMACRO_KEY_KP_9` | Keypad digits 0 through 9. |
| `UMACRO_KEY_KP_DECIMAL`, `KP_DIVIDE`, `KP_MULTIPLY`, `KP_SUBTRACT`, `KP_ADD` | Keypad decimal, divide, multiply, subtract, and add. |
| `UMACRO_KEY_KP_ENTER`, `KP_EQUAL` | Keypad Enter and equals. Some platforms map keypad Enter to the same system key as regular Enter. |
| `UMACRO_KEY_LEFT_SHIFT`, `LEFT_CONTROL`, `LEFT_ALT`, `LEFT_SUPER` | Left Shift, Control, Alt/Option, and Super/Command/Windows. |
| `UMACRO_KEY_RIGHT_SHIFT`, `RIGHT_CONTROL`, `RIGHT_ALT`, `RIGHT_SUPER` | Right Shift, Control, Alt/Option, and Super/Command/Windows. |
| `UMACRO_KEY_MENU` | Keyboard menu/application key; not every platform can map it. |

All constants in the C header have the `UMACRO_KEY_` prefix; the table leaves it
off some grouped names for readability.

## Lifecycle functions

### `umacro_status umacro_init(void)`

Initializes the current platform's mouse and keyboard backends.

- On success, returns `UMACRO_STATUS_OK`; mouse and keyboard functions can then
  be used.
- On failure, returns a backend error and leaves the library uninitialized.
  On Linux/FreeBSD it returns `UMACRO_STATUS_NOT_SUPPORTED` when no backend is
  available. Retry after resolving the permission or session issue.
- On macOS, if Accessibility permission hasn't been granted, initialization
  triggers the system's permission prompt. After granting access, the app
  usually needs to be restarted before initializing again.

The Linux and FreeBSD Wayland backends use libei through XDG Desktop Portal
RemoteDesktop when libei and liboeffis are available. That requires compositor
support and user authorization. The Linux/FreeBSD X11 backend needs a usable
`DISPLAY` and XTEST. libei sender mode doesn't support reading key state.

### `void umacro_shutdown(void)`

Closes OS handles and connections opened during initialization. Safe to call
before initialization or more than once. It returns no status. Make sure no
other thread is still using the library when you call it.

## Mouse functions

### `umacro_status umacro_mouse_move_to(int32_t x, int32_t y, uint32_t time_ms)`

Moves the pointer to screen coordinate `(x, y)`.

- `x`, `y`: target screen coordinates in pixels.
- `time_ms`: duration in milliseconds. 0 moves immediately; nonzero values move
  smoothly.
- Returns `OK`, `NOT_INITIALIZED`, or a backend error status.

Example:

```c
umacro_mouse_move_to(500, 300, 250);
```

### `umacro_status umacro_mouse_translate(double angle_degrees, int32_t distance, uint32_t time_ms)`

Moves the pointer relative to its current position.

- `angle_degrees`: angle in degrees, 0° right, 90° down, clockwise positive; must
  be finite.
- `distance`: distance in pixels; negative values reverse direction.
- `time_ms`: duration, same meaning as in `umacro_mouse_move_to()`.
- Returns `INVALID_ARGUMENT` for an invalid angle or when the computed
  displacement is outside the `int32_t` range; otherwise returns the backend
  operation status.

### `umacro_status umacro_mouse_click(umacro_mouse_button button)`

Presses and releases the specified button once.

- `button`: a valid `umacro_mouse_button` value.
- Returns an initialization, argument, or backend status.

If the backend reports that pressing failed, no release is sent. If pressing
succeeds but releasing fails, the function returns the release error status.

### `umacro_status umacro_mouse_press(umacro_mouse_button button)`

Presses and holds the specified button until `umacro_mouse_release()` is called.

Remember to release it; a button left held can get in the way of desktop
interaction.

### `umacro_status umacro_mouse_release(umacro_mouse_button button)`

Releases the specified mouse button.

`umacro_mouse_press()` and `umacro_mouse_release()` accept `UMACRO_MOUSE_LEFT`,
`RIGHT`, `MIDDLE`, `X1`, and `X2`. Values outside the enumeration return
`UMACRO_STATUS_INVALID_ARGUMENT`.

### `umacro_status umacro_mouse_wheel(umacro_wheel_direction direction, double notches)`

Scrolls the mouse wheel.

- `direction`: `UMACRO_WHEEL_UP` or `UMACRO_WHEEL_DOWN`.
- `notches`: finite number of notches between 0 and `UMACRO_MAX_WHEEL_NOTCHES`
  (1000). Zero sends no event; a positive value that rounds to zero sends one
  notch, and other values round to the nearest integer.
- Returns `INVALID_ARGUMENT` for an invalid direction or amount; otherwise
  returns the backend operation status.

## Keyboard functions

### `umacro_status umacro_key_get_pressed(umacro_key *key)`

Queries one currently held key.

- `key`: required non-null output pointer.
- On success, writes `UMACRO_KEY_NONE` if no key is detected.
- If multiple keys are held, returns only one; the selection order is
  backend-defined.
- Returns an argument, initialization, or backend query status.

### `umacro_status umacro_key_is_pressed(umacro_key key, int *pressed)`

Queries whether the specified key is currently held.

- `key`: a valid `umacro_key` value, other than `UMACRO_KEY_NONE`.
- `pressed`: required non-null output pointer. On success, writes `1` when held
  or `0` when not held.
- Returns `INVALID_ARGUMENT` for invalid input. Returns `NOT_SUPPORTED` if the
  backend can't map the key; otherwise returns the actual query status.

## Platform notes

- **Windows:** Uses Windows system input APIs for mouse movement, buttons, and
  key-state polling.
- **Linux/X11:** When X11/XTEST is available, sends mouse input through the X
  server and queries key state from that server. A usable `DISPLAY` and the
  right X11 permissions are required.
- **Linux/Wayland:** Uses libei and XDG Desktop Portal RemoteDesktop to send
  mouse, wheel, and keyboard input. Requires compositor support and user
  authorization; sender mode doesn't support reading key state.
- **macOS:** Uses CoreGraphics for mouse input and key-state queries. The
  calling app needs Accessibility permission.
- **FreeBSD:** X11 sessions use X11/XTEST, and Wayland sessions use libei when
  libei/liboeffis are available. The Linux-style FreeBSD native evdev/uinput ABI
  is no longer used by this backend.

Permissions and desktop-session restrictions are controlled by the OS. A
successful init doesn't guarantee the session stays connected or that
permissions won't be revoked later.
