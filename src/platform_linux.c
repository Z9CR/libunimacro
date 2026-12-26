#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#ifdef UMACRO_HAVE_X11
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#endif

#define UMACRO_MAX_KEYBOARDS 64

static int g_uinput_fd = -1;
static int g_keyboard_fds[UMACRO_MAX_KEYBOARDS];
static int g_keyboard_count;
static int32_t g_tracked_x;
static int32_t g_tracked_y;
static int g_screen_width = 1920;
static int g_screen_height = 1080;
static int g_use_native;

#ifdef UMACRO_HAVE_X11
static Display *g_display;
static Window g_root;
static int g_x11_screen;
#endif

static int umacro_emit(int type, int code, int value)
{
    struct input_event event;
    ssize_t written;
    memset(&event, 0, sizeof(event));
    event.type = (unsigned short)type;
    event.code = (unsigned short)code;
    event.value = value;
    written = write(g_uinput_fd, &event, sizeof(event));
    return written == (ssize_t)sizeof(event);
}

static int umacro_emit_sync(void)
{
    return umacro_emit(EV_SYN, SYN_REPORT, 0);
}

static int umacro_evdev_code(umacro_key key)
{
    switch (key) {
    case UMACRO_KEY_1: return KEY_1;
    case UMACRO_KEY_2: return KEY_2;
    case UMACRO_KEY_3: return KEY_3;
    case UMACRO_KEY_4: return KEY_4;
    case UMACRO_KEY_5: return KEY_5;
    case UMACRO_KEY_6: return KEY_6;
    case UMACRO_KEY_7: return KEY_7;
    case UMACRO_KEY_8: return KEY_8;
    case UMACRO_KEY_9: return KEY_9;
    case UMACRO_KEY_0: return KEY_0;
    case UMACRO_KEY_A: return KEY_A;
    case UMACRO_KEY_B: return KEY_B;
    case UMACRO_KEY_C: return KEY_C;
    case UMACRO_KEY_D: return KEY_D;
    case UMACRO_KEY_E: return KEY_E;
    case UMACRO_KEY_F: return KEY_F;
    case UMACRO_KEY_G: return KEY_G;
    case UMACRO_KEY_H: return KEY_H;
    case UMACRO_KEY_I: return KEY_I;
    case UMACRO_KEY_J: return KEY_J;
    case UMACRO_KEY_K: return KEY_K;
    case UMACRO_KEY_L: return KEY_L;
    case UMACRO_KEY_M: return KEY_M;
    case UMACRO_KEY_N: return KEY_N;
    case UMACRO_KEY_O: return KEY_O;
    case UMACRO_KEY_P: return KEY_P;
    case UMACRO_KEY_Q: return KEY_Q;
    case UMACRO_KEY_R: return KEY_R;
    case UMACRO_KEY_S: return KEY_S;
    case UMACRO_KEY_T: return KEY_T;
    case UMACRO_KEY_U: return KEY_U;
    case UMACRO_KEY_V: return KEY_V;
    case UMACRO_KEY_W: return KEY_W;
    case UMACRO_KEY_X: return KEY_X;
    case UMACRO_KEY_Y: return KEY_Y;
    case UMACRO_KEY_Z: return KEY_Z;
    case UMACRO_KEY_ESCAPE: return KEY_ESC;
    case UMACRO_KEY_ENTER: return KEY_ENTER;
    case UMACRO_KEY_TAB: return KEY_TAB;
    case UMACRO_KEY_BACKSPACE: return KEY_BACKSPACE;
    case UMACRO_KEY_INSERT: return KEY_INSERT;
    case UMACRO_KEY_DELETE: return KEY_DELETE;
    case UMACRO_KEY_RIGHT: return KEY_RIGHT;
    case UMACRO_KEY_LEFT: return KEY_LEFT;
    case UMACRO_KEY_DOWN: return KEY_DOWN;
    case UMACRO_KEY_UP: return KEY_UP;
    case UMACRO_KEY_PAGE_UP: return KEY_PAGEUP;
    case UMACRO_KEY_PAGE_DOWN: return KEY_PAGEDOWN;
    case UMACRO_KEY_HOME: return KEY_HOME;
    case UMACRO_KEY_END: return KEY_END;
    case UMACRO_KEY_CAPS_LOCK: return KEY_CAPSLOCK;
    case UMACRO_KEY_SCROLL_LOCK: return KEY_SCROLLLOCK;
    case UMACRO_KEY_NUM_LOCK: return KEY_NUMLOCK;
    case UMACRO_KEY_PRINT_SCREEN: return KEY_SYSRQ;
    case UMACRO_KEY_PAUSE: return KEY_PAUSE;
    case UMACRO_KEY_LEFT_SHIFT: return KEY_LEFTSHIFT;
    case UMACRO_KEY_LEFT_CONTROL: return KEY_LEFTCTRL;
    case UMACRO_KEY_LEFT_ALT: return KEY_LEFTALT;
    case UMACRO_KEY_LEFT_SUPER: return KEY_LEFTMETA;
    case UMACRO_KEY_RIGHT_SHIFT: return KEY_RIGHTSHIFT;
    case UMACRO_KEY_RIGHT_CONTROL: return KEY_RIGHTCTRL;
    case UMACRO_KEY_RIGHT_ALT: return KEY_RIGHTALT;
    case UMACRO_KEY_RIGHT_SUPER: return KEY_RIGHTMETA;
    case UMACRO_KEY_MENU: return KEY_MENU;
    case UMACRO_KEY_SPACE: return KEY_SPACE;
    case UMACRO_KEY_MINUS: return KEY_MINUS;
    case UMACRO_KEY_EQUAL: return KEY_EQUAL;
    case UMACRO_KEY_LEFT_BRACKET: return KEY_LEFTBRACE;
    case UMACRO_KEY_RIGHT_BRACKET: return KEY_RIGHTBRACE;
    case UMACRO_KEY_BACKSLASH: return KEY_BACKSLASH;
    case UMACRO_KEY_SEMICOLON: return KEY_SEMICOLON;
    case UMACRO_KEY_APOSTROPHE: return KEY_APOSTROPHE;
    case UMACRO_KEY_GRAVE: return KEY_GRAVE;
    case UMACRO_KEY_COMMA: return KEY_COMMA;
    case UMACRO_KEY_PERIOD: return KEY_DOT;
    case UMACRO_KEY_SLASH: return KEY_SLASH;
    case UMACRO_KEY_F1: return KEY_F1;
    case UMACRO_KEY_F2: return KEY_F2;
    case UMACRO_KEY_F3: return KEY_F3;
    case UMACRO_KEY_F4: return KEY_F4;
    case UMACRO_KEY_F5: return KEY_F5;
    case UMACRO_KEY_F6: return KEY_F6;
    case UMACRO_KEY_F7: return KEY_F7;
    case UMACRO_KEY_F8: return KEY_F8;
    case UMACRO_KEY_F9: return KEY_F9;
    case UMACRO_KEY_F10: return KEY_F10;
    case UMACRO_KEY_F11: return KEY_F11;
    case UMACRO_KEY_F12: return KEY_F12;
    case UMACRO_KEY_KP_0: return KEY_KP0;
    case UMACRO_KEY_KP_1: return KEY_KP1;
    case UMACRO_KEY_KP_2: return KEY_KP2;
    case UMACRO_KEY_KP_3: return KEY_KP3;
    case UMACRO_KEY_KP_4: return KEY_KP4;
    case UMACRO_KEY_KP_5: return KEY_KP5;
    case UMACRO_KEY_KP_6: return KEY_KP6;
    case UMACRO_KEY_KP_7: return KEY_KP7;
    case UMACRO_KEY_KP_8: return KEY_KP8;
    case UMACRO_KEY_KP_9: return KEY_KP9;
    case UMACRO_KEY_KP_DECIMAL: return KEY_KPDOT;
    case UMACRO_KEY_KP_DIVIDE: return KEY_KPSLASH;
    case UMACRO_KEY_KP_MULTIPLY: return KEY_KPASTERISK;
    case UMACRO_KEY_KP_SUBTRACT: return KEY_KPMINUS;
    case UMACRO_KEY_KP_ADD: return KEY_KPPLUS;
    case UMACRO_KEY_KP_ENTER: return KEY_KPENTER;
    case UMACRO_KEY_KP_EQUAL: return KEY_KPEQUAL;
    default: return -1;
    }
}

static umacro_status umacro_native_key_pressed(umacro_key key,
                                                  int *pressed)
{
    unsigned char bits[(KEY_CNT + 7) / 8];
    int code = umacro_evdev_code(key);
    int i;
    int queried = 0;
    if (code < 0) {
        return UMACRO_STATUS_NOT_SUPPORTED;
    }
    if (g_keyboard_count == 0) {
        return UMACRO_STATUS_ERROR;
    }
    *pressed = 0;
    for (i = 0; i < g_keyboard_count; ++i) {
        memset(bits, 0, sizeof(bits));
        if (ioctl(g_keyboard_fds[i], EVIOCGKEY(sizeof(bits)), bits) < 0) {
            continue;
        }
        queried = 1;
        if ((bits[code / 8] & (1U << (code % 8))) != 0U) {
            *pressed = 1;
            break;
        }
    }
    return queried ? UMACRO_STATUS_OK : UMACRO_STATUS_ERROR;
}

#ifdef UMACRO_HAVE_X11
static KeySym umacro_keysym(umacro_key key)
{
    if ((key >= UMACRO_KEY_A && key <= UMACRO_KEY_Z) ||
        (key >= UMACRO_KEY_0 && key <= UMACRO_KEY_9) ||
        key == UMACRO_KEY_SPACE) {
        return (KeySym)key;
    }
    switch (key) {
    case UMACRO_KEY_ESCAPE: return XK_Escape;
    case UMACRO_KEY_ENTER: return XK_Return;
    case UMACRO_KEY_TAB: return XK_Tab;
    case UMACRO_KEY_BACKSPACE: return XK_BackSpace;
    case UMACRO_KEY_INSERT: return XK_Insert;
    case UMACRO_KEY_DELETE: return XK_Delete;
    case UMACRO_KEY_RIGHT: return XK_Right;
    case UMACRO_KEY_LEFT: return XK_Left;
    case UMACRO_KEY_DOWN: return XK_Down;
    case UMACRO_KEY_UP: return XK_Up;
    case UMACRO_KEY_PAGE_UP: return XK_Prior;
    case UMACRO_KEY_PAGE_DOWN: return XK_Next;
    case UMACRO_KEY_HOME: return XK_Home;
    case UMACRO_KEY_END: return XK_End;
    case UMACRO_KEY_CAPS_LOCK: return XK_Caps_Lock;
    case UMACRO_KEY_SCROLL_LOCK: return XK_Scroll_Lock;
    case UMACRO_KEY_NUM_LOCK: return XK_Num_Lock;
    case UMACRO_KEY_PRINT_SCREEN: return XK_Print;
    case UMACRO_KEY_PAUSE: return XK_Pause;
    case UMACRO_KEY_LEFT_SHIFT: return XK_Shift_L;
    case UMACRO_KEY_RIGHT_SHIFT: return XK_Shift_R;
    case UMACRO_KEY_LEFT_CONTROL: return XK_Control_L;
    case UMACRO_KEY_RIGHT_CONTROL: return XK_Control_R;
    case UMACRO_KEY_LEFT_ALT: return XK_Alt_L;
    case UMACRO_KEY_RIGHT_ALT: return XK_Alt_R;
    case UMACRO_KEY_LEFT_SUPER: return XK_Super_L;
    case UMACRO_KEY_RIGHT_SUPER: return XK_Super_R;
    case UMACRO_KEY_MENU: return XK_Menu;
    case UMACRO_KEY_F1: return XK_F1;
    case UMACRO_KEY_F2: return XK_F2;
    case UMACRO_KEY_F3: return XK_F3;
    case UMACRO_KEY_F4: return XK_F4;
    case UMACRO_KEY_F5: return XK_F5;
    case UMACRO_KEY_F6: return XK_F6;
    case UMACRO_KEY_F7: return XK_F7;
    case UMACRO_KEY_F8: return XK_F8;
    case UMACRO_KEY_F9: return XK_F9;
    case UMACRO_KEY_F10: return XK_F10;
    case UMACRO_KEY_F11: return XK_F11;
    case UMACRO_KEY_F12: return XK_F12;
    case UMACRO_KEY_KP_0: return XK_KP_0;
    case UMACRO_KEY_KP_1: return XK_KP_1;
    case UMACRO_KEY_KP_2: return XK_KP_2;
    case UMACRO_KEY_KP_3: return XK_KP_3;
    case UMACRO_KEY_KP_4: return XK_KP_4;
    case UMACRO_KEY_KP_5: return XK_KP_5;
    case UMACRO_KEY_KP_6: return XK_KP_6;
    case UMACRO_KEY_KP_7: return XK_KP_7;
    case UMACRO_KEY_KP_8: return XK_KP_8;
    case UMACRO_KEY_KP_9: return XK_KP_9;
    case UMACRO_KEY_KP_DECIMAL: return XK_KP_Decimal;
    case UMACRO_KEY_KP_DIVIDE: return XK_KP_Divide;
    case UMACRO_KEY_KP_MULTIPLY: return XK_KP_Multiply;
    case UMACRO_KEY_KP_SUBTRACT: return XK_KP_Subtract;
    case UMACRO_KEY_KP_ADD: return XK_KP_Add;
    case UMACRO_KEY_KP_ENTER: return XK_KP_Enter;
    case UMACRO_KEY_KP_EQUAL: return XK_KP_Equal;
    case UMACRO_KEY_APOSTROPHE: return XK_apostrophe;
    case UMACRO_KEY_COMMA: return XK_comma;
    case UMACRO_KEY_MINUS: return XK_minus;
    case UMACRO_KEY_PERIOD: return XK_period;
    case UMACRO_KEY_SLASH: return XK_slash;
    case UMACRO_KEY_SEMICOLON: return XK_semicolon;
    case UMACRO_KEY_EQUAL: return XK_equal;
    case UMACRO_KEY_LEFT_BRACKET: return XK_bracketleft;
    case UMACRO_KEY_BACKSLASH: return XK_backslash;
    case UMACRO_KEY_RIGHT_BRACKET: return XK_bracketright;
    case UMACRO_KEY_GRAVE: return XK_grave;
    default: return NoSymbol;
    }
}

static umacro_status umacro_x11_key_pressed(umacro_key key, int *pressed)
{
    char keys[32];
    KeyCode code;
    KeySym sym = umacro_keysym(key);
    if (sym == NoSymbol) {
        return UMACRO_STATUS_NOT_SUPPORTED;
    }
    code = XKeysymToKeycode(g_display, sym);
    if (code == 0) {
        *pressed = 0;
        return UMACRO_STATUS_OK;
    }
    XQueryKeymap(g_display, keys);
    *pressed = (keys[code >> 3] & (1 << (code & 7))) != 0;
    return UMACRO_STATUS_OK;
}
#endif

static umacro_status umacro_native_init(void)
{
    struct uinput_user_dev device;
    DIR *input_dir;
    struct dirent *entry;
    struct fb_var_screeninfo screen_info;
    int framebuffer;

    framebuffer = open("/dev/fb0", O_RDONLY);
    if (framebuffer >= 0) {
        if (ioctl(framebuffer, FBIOGET_VSCREENINFO, &screen_info) == 0 &&
            screen_info.xres > 1U && screen_info.yres > 1U) {
            g_screen_width = (int)screen_info.xres;
            g_screen_height = (int)screen_info.yres;
        }
        close(framebuffer);
    }
    g_uinput_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (g_uinput_fd < 0) {
        return UMACRO_STATUS_ERROR;
    }
    if (ioctl(g_uinput_fd, UI_SET_EVBIT, EV_KEY) < 0 ||
        ioctl(g_uinput_fd, UI_SET_EVBIT, EV_REL) < 0 ||
        ioctl(g_uinput_fd, UI_SET_EVBIT, EV_ABS) < 0 ||
        ioctl(g_uinput_fd, UI_SET_EVBIT, EV_SYN) < 0 ||
        ioctl(g_uinput_fd, UI_SET_KEYBIT, BTN_LEFT) < 0 ||
        ioctl(g_uinput_fd, UI_SET_KEYBIT, BTN_RIGHT) < 0 ||
        ioctl(g_uinput_fd, UI_SET_KEYBIT, BTN_MIDDLE) < 0 ||
        ioctl(g_uinput_fd, UI_SET_KEYBIT, BTN_SIDE) < 0 ||
        ioctl(g_uinput_fd, UI_SET_KEYBIT, BTN_EXTRA) < 0 ||
        ioctl(g_uinput_fd, UI_SET_RELBIT, REL_X) < 0 ||
        ioctl(g_uinput_fd, UI_SET_RELBIT, REL_Y) < 0 ||
        ioctl(g_uinput_fd, UI_SET_RELBIT, REL_WHEEL) < 0 ||
        ioctl(g_uinput_fd, UI_SET_ABSBIT, ABS_X) < 0 ||
        ioctl(g_uinput_fd, UI_SET_ABSBIT, ABS_Y) < 0) {
        close(g_uinput_fd);
        g_uinput_fd = -1;
        return UMACRO_STATUS_ERROR;
    }
    memset(&device, 0, sizeof(device));
    (void)snprintf(device.name, UINPUT_MAX_NAME_SIZE, "libunimacro");
    device.id.bustype = BUS_USB;
    device.id.vendor = 0x1145;
    device.id.product = 0x2222;
    device.absmin[ABS_X] = 0;
    device.absmax[ABS_X] = 65535;
    device.absmin[ABS_Y] = 0;
    device.absmax[ABS_Y] = 65535;
    if (write(g_uinput_fd, &device, sizeof(device)) !=
            (ssize_t)sizeof(device) ||
        ioctl(g_uinput_fd, UI_DEV_CREATE) < 0) {
        close(g_uinput_fd);
        g_uinput_fd = -1;
        return UMACRO_STATUS_ERROR;
    }

    input_dir = opendir("/dev/input");
    if (input_dir == NULL) {
        return UMACRO_STATUS_OK;
    }
    while ((entry = readdir(input_dir)) != NULL &&
           g_keyboard_count < UMACRO_MAX_KEYBOARDS) {
        char path[256];
        unsigned long evbits = 0;
        int fd;
        if (strncmp(entry->d_name, "event", 5) != 0) {
            continue;
        }
        if (snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name) >=
            (int)sizeof(path)) {
            continue;
        }
        fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) {
            continue;
        }
        if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), &evbits) == 0 &&
            (evbits & (1UL << EV_KEY)) != 0UL) {
            g_keyboard_fds[g_keyboard_count++] = fd;
        } else {
            close(fd);
        }
    }
    closedir(input_dir);
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_init(void)
{
    const char *wayland = getenv("WAYLAND_DISPLAY");
    const char *session = getenv("XDG_SESSION_TYPE");
    int wayland_session = (wayland != NULL && wayland[0] != '\0') ||
                          (session != NULL && strcmp(session, "wayland") == 0);
#ifdef UMACRO_HAVE_X11
    if (!wayland_session && getenv("DISPLAY") != NULL) {
        XInitThreads();
        g_display = XOpenDisplay(NULL);
        if (g_display != NULL) {
            int event_base;
            int error_base;
            int major = 2;
            int minor = 2;
            g_root = DefaultRootWindow(g_display);
            g_x11_screen = DefaultScreen(g_display);
            if (XTestQueryExtension(g_display, &event_base, &error_base,
                                    &major, &minor)) {
                g_use_native = 0;
                return UMACRO_STATUS_OK;
            }
            XCloseDisplay(g_display);
            g_display = NULL;
        }
    }
#else
    (void)wayland_session;
#endif
    g_tracked_x = 0;
    g_tracked_y = 0;
    if (umacro_native_init() != UMACRO_STATUS_OK) {
        return UMACRO_STATUS_ERROR;
    }
    g_use_native = 1;
    return UMACRO_STATUS_OK;
}

void umacro_platform_shutdown(void)
{
    int i;
    if (g_uinput_fd >= 0) {
        (void)ioctl(g_uinput_fd, UI_DEV_DESTROY);
        close(g_uinput_fd);
        g_uinput_fd = -1;
    }
    for (i = 0; i < g_keyboard_count; ++i) {
        close(g_keyboard_fds[i]);
        g_keyboard_fds[i] = -1;
    }
    g_keyboard_count = 0;
    g_tracked_x = 0;
    g_tracked_y = 0;
#ifdef UMACRO_HAVE_X11
    if (g_display != NULL) {
        XCloseDisplay(g_display);
        g_display = NULL;
    }
#endif
}

umacro_status umacro_platform_get_position(int32_t *x, int32_t *y)
{
    if (x == NULL || y == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        Window root_return;
        Window child_return;
        int root_x;
        int root_y;
        int win_x;
        int win_y;
        unsigned int mask;
        if (!XQueryPointer(g_display, g_root, &root_return, &child_return,
                           &root_x, &root_y, &win_x, &win_y, &mask)) {
            return UMACRO_STATUS_ERROR;
        }
        *x = root_x;
        *y = root_y;
        return UMACRO_STATUS_OK;
    }
#endif
    *x = g_tracked_x;
    *y = g_tracked_y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_to(int32_t x, int32_t y)
{
    int abs_x;
    int abs_y;
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        if (!XTestFakeMotionEvent(g_display, g_x11_screen, x, y, CurrentTime)) {
            return UMACRO_STATUS_ERROR;
        }
        XFlush(g_display);
        return UMACRO_STATUS_OK;
    }
#endif
    if (g_uinput_fd < 0) {
        return UMACRO_STATUS_ERROR;
    }
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= g_screen_width) x = g_screen_width - 1;
    if (y >= g_screen_height) y = g_screen_height - 1;
    abs_x = (int)(((int64_t)x * 65535 + (g_screen_width - 1) / 2) /
                  (g_screen_width - 1));
    abs_y = (int)(((int64_t)y * 65535 + (g_screen_height - 1) / 2) /
                  (g_screen_height - 1));
    if (!umacro_emit(EV_ABS, ABS_X, abs_x) ||
        !umacro_emit(EV_ABS, ABS_Y, abs_y) || !umacro_emit_sync()) {
        return UMACRO_STATUS_ERROR;
    }
    g_tracked_x = x;
    g_tracked_y = y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_by(int32_t dx, int32_t dy)
{
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        Window root_return;
        Window child_return;
        int root_x;
        int root_y;
        int win_x;
        int win_y;
        int64_t next_x;
        int64_t next_y;
        unsigned int mask;
        if (!XQueryPointer(g_display, g_root, &root_return, &child_return,
                           &root_x, &root_y, &win_x, &win_y, &mask)) {
            return UMACRO_STATUS_ERROR;
        }
        next_x = (int64_t)root_x + dx;
        next_y = (int64_t)root_y + dy;
        if (next_x < INT32_MIN || next_x > INT32_MAX ||
            next_y < INT32_MIN || next_y > INT32_MAX) {
            return UMACRO_STATUS_INVALID_ARGUMENT;
        }
        if (!XTestFakeMotionEvent(g_display, g_x11_screen, (int)next_x,
                                  (int)next_y, CurrentTime)) {
            return UMACRO_STATUS_ERROR;
        }
        XFlush(g_display);
        return UMACRO_STATUS_OK;
    }
#endif
    if (g_uinput_fd < 0) {
        return UMACRO_STATUS_ERROR;
    }
    if ((dx != 0 && !umacro_emit(EV_REL, REL_X, dx)) ||
        (dy != 0 && !umacro_emit(EV_REL, REL_Y, dy)) ||
        ((dx != 0 || dy != 0) && !umacro_emit_sync())) {
        return UMACRO_STATUS_ERROR;
    }
    if ((int64_t)g_tracked_x + dx < INT32_MIN) {
        g_tracked_x = INT32_MIN;
    } else if ((int64_t)g_tracked_x + dx > INT32_MAX) {
        g_tracked_x = INT32_MAX;
    } else {
        g_tracked_x += dx;
    }
    if ((int64_t)g_tracked_y + dy < INT32_MIN) {
        g_tracked_y = INT32_MIN;
    } else if ((int64_t)g_tracked_y + dy > INT32_MAX) {
        g_tracked_y = INT32_MAX;
    } else {
        g_tracked_y += dy;
    }
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_button(umacro_mouse_button button, int down)
{
    static const int evdev_buttons[] = {
        BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA
    };
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        static const unsigned int x_buttons[] = {1, 3, 2, 8, 9};
        if (!XTestFakeButtonEvent(g_display, x_buttons[button], down, CurrentTime)) {
            return UMACRO_STATUS_ERROR;
        }
        XFlush(g_display);
        return UMACRO_STATUS_OK;
    }
#endif
    return umacro_emit(EV_KEY, evdev_buttons[button], down ? 1 : 0) &&
                   umacro_emit_sync()
        ? UMACRO_STATUS_OK
        : UMACRO_STATUS_ERROR;
}

umacro_status umacro_platform_wheel(int delta)
{
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        unsigned int button = delta > 0 ? 4U : 5U;
        int i;
        for (i = 0; i < abs(delta); ++i) {
            if (!XTestFakeButtonEvent(g_display, button, True, CurrentTime) ||
                !XTestFakeButtonEvent(g_display, button, False, CurrentTime)) {
                return UMACRO_STATUS_ERROR;
            }
        }
        XFlush(g_display);
        return UMACRO_STATUS_OK;
    }
#endif
    return umacro_emit(EV_REL, REL_WHEEL, delta) && umacro_emit_sync()
        ? UMACRO_STATUS_OK
        : UMACRO_STATUS_ERROR;
}

umacro_status umacro_platform_key_pressed(umacro_key key, int *pressed)
{
    if (pressed == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
#ifdef UMACRO_HAVE_X11
    if (!g_use_native) {
        return umacro_x11_key_pressed(key, pressed);
    }
#endif
    return umacro_native_key_pressed(key, pressed);
}

umacro_status umacro_platform_get_key(umacro_key *key)
{
    int value;
    int queried = 0;
    if (key == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    for (value = 1; value <= UMACRO_KEY_MENU; ++value) {
        int pressed = 0;
        umacro_status status = umacro_platform_key_pressed(
            (umacro_key)value, &pressed);
        if (status == UMACRO_STATUS_OK) {
            queried = 1;
        }
        if (status == UMACRO_STATUS_OK && pressed) {
            *key = (umacro_key)value;
            return UMACRO_STATUS_OK;
        }
    }
    if (!queried) {
        return UMACRO_STATUS_ERROR;
    }
    *key = UMACRO_KEY_NONE;
    return UMACRO_STATUS_OK;
}

void umacro_platform_sleep(uint32_t milliseconds)
{
    struct timespec delay;
    delay.tv_sec = (time_t)(milliseconds / 1000U);
    delay.tv_nsec = (long)(milliseconds % 1000U) * 1000000L;
    while (nanosleep(&delay, &delay) < 0) {
    }
}
