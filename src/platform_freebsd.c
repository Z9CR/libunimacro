#define _POSIX_C_SOURCE 199309L
#include "internal.h"

#include <X11/Xlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XTest.h>
#include <limits.h>
#include <time.h>

static Display *g_display;
static Window g_root;
static int g_screen;

static KeySym umacro_keysym(umacro_key key)
{
    if ((key >= UMACRO_KEY_A && key <= UMACRO_KEY_Z) ||
        (key >= UMACRO_KEY_0 && key <= UMACRO_KEY_9) ||
        key == UMACRO_KEY_SPACE) {
        return (KeySym)key;
    }
    switch (key) {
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
    default: return NoSymbol;
    }
}

umacro_status umacro_platform_init(void)
{
    int event_base;
    int error_base;
    int major = 2;
    int minor = 2;
    XInitThreads();
    g_display = XOpenDisplay(NULL);
    if (g_display == NULL) {
        return UMACRO_STATUS_ERROR;
    }
    g_screen = DefaultScreen(g_display);
    g_root = RootWindow(g_display, g_screen);
    if (!XTestQueryExtension(g_display, &event_base, &error_base,
                             &major, &minor)) {
        XCloseDisplay(g_display);
        g_display = NULL;
        return UMACRO_STATUS_NOT_SUPPORTED;
    }
    return UMACRO_STATUS_OK;
}

void umacro_platform_shutdown(void)
{
    if (g_display != NULL) {
        XCloseDisplay(g_display);
        g_display = NULL;
    }
}

umacro_status umacro_platform_get_position(int32_t *x, int32_t *y)
{
    Window root_return;
    Window child_return;
    int root_x;
    int root_y;
    int win_x;
    int win_y;
    unsigned int mask;
    if (x == NULL || y == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    if (g_display == NULL ||
        !XQueryPointer(g_display, g_root, &root_return, &child_return,
                       &root_x, &root_y, &win_x, &win_y, &mask)) {
        return UMACRO_STATUS_ERROR;
    }
    *x = root_x;
    *y = root_y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_to(int32_t x, int32_t y)
{
    if (g_display == NULL ||
        !XTestFakeMotionEvent(g_display, g_screen, x, y, CurrentTime)) {
        return UMACRO_STATUS_ERROR;
    }
    XFlush(g_display);
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_by(int32_t dx, int32_t dy)
{
    Window root_return;
    Window child_return;
    int root_x;
    int root_y;
    int win_x;
    int win_y;
    int64_t next_x;
    int64_t next_y;
    unsigned int mask;
    if (g_display == NULL ||
        !XQueryPointer(g_display, g_root, &root_return, &child_return,
                       &root_x, &root_y, &win_x, &win_y, &mask)) {
        return UMACRO_STATUS_ERROR;
    }
    next_x = (int64_t)root_x + dx;
    next_y = (int64_t)root_y + dy;
    if (next_x < INT32_MIN || next_x > INT32_MAX ||
        next_y < INT32_MIN || next_y > INT32_MAX) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    if (!XTestFakeMotionEvent(g_display, g_screen, (int)next_x,
                              (int)next_y, CurrentTime)) {
        return UMACRO_STATUS_ERROR;
    }
    XFlush(g_display);
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_button(umacro_mouse_button button, int down)
{
    static const unsigned int buttons[] = {1, 3, 2, 8, 9};
    if (g_display == NULL ||
        !XTestFakeButtonEvent(g_display, buttons[button], down, CurrentTime)) {
        return UMACRO_STATUS_ERROR;
    }
    XFlush(g_display);
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_wheel(int delta)
{
    unsigned int button;
    int i;
    if (g_display == NULL) {
        return UMACRO_STATUS_ERROR;
    }
    button = delta > 0 ? 4U : 5U;
    for (i = 0; i < (delta > 0 ? delta : -delta); ++i) {
        if (!XTestFakeButtonEvent(g_display, button, True, CurrentTime) ||
            !XTestFakeButtonEvent(g_display, button, False, CurrentTime)) {
            return UMACRO_STATUS_ERROR;
        }
    }
    XFlush(g_display);
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_key_pressed(umacro_key key, int *pressed)
{
    char keys[32];
    KeySym sym;
    KeyCode code;
    if (pressed == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    sym = umacro_keysym(key);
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

umacro_status umacro_platform_get_key(umacro_key *key)
{
    int value;
    int queried = 0;
    if (key == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    for (value = 32; value <= UMACRO_KEY_MENU; ++value) {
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
