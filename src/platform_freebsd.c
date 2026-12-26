#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

enum umacro_freebsd_backend {
    UMACRO_FREEBSD_BACKEND_NONE = 0,
    UMACRO_FREEBSD_BACKEND_X11,
    UMACRO_FREEBSD_BACKEND_EI
};

static enum umacro_freebsd_backend g_backend;

umacro_status umacro_platform_init(void)
{
#if defined(UMACRO_HAVE_X11)
    const char *wayland = getenv("WAYLAND_DISPLAY");
    const char *session = getenv("XDG_SESSION_TYPE");
    int wayland_session = (wayland != NULL && wayland[0] != '\0') ||
                          (session != NULL && strcmp(session, "wayland") == 0);
    if (!wayland_session && getenv("DISPLAY") != NULL) {
        umacro_status status = umacro_x11_platform_init();
        if (status == UMACRO_STATUS_OK) {
            g_backend = UMACRO_FREEBSD_BACKEND_X11;
            return UMACRO_STATUS_OK;
        }
    }
#endif

#if defined(UMACRO_HAVE_LIBEI)
    if (umacro_ei_platform_init() == UMACRO_STATUS_OK) {
        g_backend = UMACRO_FREEBSD_BACKEND_EI;
        return UMACRO_STATUS_OK;
    }
#endif

    g_backend = UMACRO_FREEBSD_BACKEND_NONE;
    return UMACRO_STATUS_NOT_SUPPORTED;
}

void umacro_platform_shutdown(void)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        umacro_x11_platform_shutdown();
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        umacro_ei_platform_shutdown();
#endif
    g_backend = UMACRO_FREEBSD_BACKEND_NONE;
}

umacro_status umacro_platform_get_position(int32_t *x, int32_t *y)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_get_position(x, y);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_get_position(x, y);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_move_to(int32_t x, int32_t y)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_move_to(x, y);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_move_to(x, y);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_move_by(int32_t dx, int32_t dy)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_move_by(dx, dy);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_move_by(dx, dy);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_button(umacro_mouse_button button, int down)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_button(button, down);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_button(button, down);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_wheel(int delta)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_wheel(delta);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_wheel(delta);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_key_pressed(umacro_key key, int *pressed)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_key_pressed(key, pressed);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_key_pressed(key, pressed);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

umacro_status umacro_platform_get_key(umacro_key *key)
{
#if defined(UMACRO_HAVE_X11)
    if (g_backend == UMACRO_FREEBSD_BACKEND_X11)
        return umacro_x11_platform_get_key(key);
#endif
#if defined(UMACRO_HAVE_LIBEI)
    if (g_backend == UMACRO_FREEBSD_BACKEND_EI)
        return umacro_ei_platform_get_key(key);
#endif
    return UMACRO_STATUS_NOT_INITIALIZED;
}

void umacro_platform_sleep(uint32_t milliseconds)
{
    struct timespec delay;
    delay.tv_sec = (time_t)(milliseconds / 1000U);
    delay.tv_nsec = (long)(milliseconds % 1000U) * 1000000L;
    while (nanosleep(&delay, &delay) < 0) {
    }
}
