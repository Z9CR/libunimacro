#define _POSIX_C_SOURCE 200809L
#include "internal.h"

#include <errno.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <libei-1.0/libei.h>
#include <libei-1.0/liboeffis.h>

#define BTN_LEFT 0x110
#define BTN_RIGHT 0x111
#define BTN_MIDDLE 0x112
#define BTN_SIDE 0x113
#define BTN_EXTRA 0x114

static struct ei *g_ei;
static struct oeffis *g_oeffis;
static struct ei_seat *g_seat;
static struct ei_device *g_pointer;
static struct ei_device *g_absolute;
static struct ei_device *g_keyboard;
static int g_pointer_active;
static int g_absolute_active;
static int g_keyboard_active;
static uint32_t g_sequence;
static int32_t g_tracked_x;
static int32_t g_tracked_y;

static void umacro_ei_dispatch(void)
{
    struct ei_event *event;
    ei_dispatch(g_ei);
    while ((event = ei_get_event(g_ei)) != NULL) {
        enum ei_event_type type = ei_event_get_type(event);
        switch (type) {
        case EI_EVENT_SEAT_ADDED:
            if (g_seat == NULL) {
                g_seat = ei_seat_ref(ei_event_get_seat(event));
                ei_seat_bind_capabilities(
                    g_seat,
                    EI_DEVICE_CAP_POINTER,
                    EI_DEVICE_CAP_POINTER_ABSOLUTE,
                    EI_DEVICE_CAP_KEYBOARD,
                    EI_DEVICE_CAP_BUTTON,
                    EI_DEVICE_CAP_SCROLL,
                    NULL);
            }
            break;
        case EI_EVENT_SEAT_REMOVED:
            if (ei_event_get_seat(event) == g_seat)
                g_seat = ei_seat_unref(g_seat);
            break;
        case EI_EVENT_DEVICE_ADDED: {
            struct ei_device *device = ei_event_get_device(event);
            if (ei_device_has_capability(device, EI_DEVICE_CAP_POINTER_ABSOLUTE) &&
                g_absolute == NULL)
                g_absolute = ei_device_ref(device);
            if (ei_device_has_capability(device, EI_DEVICE_CAP_POINTER) &&
                g_pointer == NULL)
                g_pointer = ei_device_ref(device);
            if (ei_device_has_capability(device, EI_DEVICE_CAP_KEYBOARD) &&
                g_keyboard == NULL)
                g_keyboard = ei_device_ref(device);
            break;
        }
        case EI_EVENT_DEVICE_RESUMED:
            if (ei_event_get_device(event) == g_pointer) {
                g_pointer_active = 1;
                ei_device_start_emulating(g_pointer, ++g_sequence);
            } else if (ei_event_get_device(event) == g_absolute) {
                g_absolute_active = 1;
                ei_device_start_emulating(g_absolute, ++g_sequence);
            } else if (ei_event_get_device(event) == g_keyboard) {
                g_keyboard_active = 1;
                ei_device_start_emulating(g_keyboard, ++g_sequence);
            }
            break;
        case EI_EVENT_DEVICE_PAUSED:
            if (ei_event_get_device(event) == g_pointer)
                g_pointer_active = 0;
            else if (ei_event_get_device(event) == g_absolute)
                g_absolute_active = 0;
            else if (ei_event_get_device(event) == g_keyboard)
                g_keyboard_active = 0;
            break;
        case EI_EVENT_DEVICE_REMOVED:
            if (ei_event_get_device(event) == g_pointer) {
                g_pointer = ei_device_unref(g_pointer);
                g_pointer_active = 0;
            } else if (ei_event_get_device(event) == g_absolute) {
                g_absolute = ei_device_unref(g_absolute);
                g_absolute_active = 0;
            } else if (ei_event_get_device(event) == g_keyboard) {
                g_keyboard = ei_device_unref(g_keyboard);
                g_keyboard_active = 0;
            }
            break;
        default:
            break;
        }
        ei_event_unref(event);
    }
}

static void umacro_oeffis_dispatch(void)
{
    enum oeffis_event_type type;
    if (g_oeffis == NULL)
        return;
    oeffis_dispatch(g_oeffis);
    type = oeffis_get_event(g_oeffis);
    if (type == OEFFIS_EVENT_DISCONNECTED || type == OEFFIS_EVENT_CLOSED) {
        g_oeffis = oeffis_unref(g_oeffis);
    }
}

static int umacro_ei_wait(int milliseconds)
{
    struct pollfd fds[2];
    nfds_t count = 0;
    int ei_fd = g_ei != NULL ? ei_get_fd(g_ei) : -1;
    int oeffis_fd = g_oeffis != NULL ? oeffis_get_fd(g_oeffis) : -1;
    if (ei_fd >= 0) {
        fds[count].fd = ei_fd;
        fds[count].events = POLLIN;
        fds[count].revents = 0;
        ++count;
    }
    if (oeffis_fd >= 0) {
        fds[count].fd = oeffis_fd;
        fds[count].events = POLLIN;
        fds[count].revents = 0;
        ++count;
    }
    if (count == 0)
        return 0;
    if (poll(fds, count, milliseconds) <= 0)
        return 0;
    if (g_ei != NULL && ei_fd >= 0)
        umacro_ei_dispatch();
    if (g_oeffis != NULL && oeffis_fd >= 0)
        umacro_oeffis_dispatch();
    return 1;
}

static int umacro_ei_has_devices(void)
{
    return (g_pointer != NULL && g_pointer_active) ||
           (g_absolute != NULL && g_absolute_active) ||
           (g_keyboard != NULL && g_keyboard_active);
}

umacro_status umacro_ei_platform_init(void)
{
    const char *socket = getenv("LIBEI_SOCKET");
    int eis_fd;
    int i;

    g_tracked_x = 0;
    g_tracked_y = 0;
    g_sequence = 0;

    g_ei = ei_new_sender(NULL);
    if (g_ei == NULL)
        return UMACRO_STATUS_ERROR;
    ei_configure_name(g_ei, "libunimacro");

    if (socket != NULL) {
        if (ei_setup_backend_socket(g_ei, socket) != 0)
            goto fail;
    } else {
        g_oeffis = oeffis_new(NULL);
        if (g_oeffis == NULL)
            goto fail;
        oeffis_create_session(
            g_oeffis,
            OEFFIS_DEVICE_POINTER | OEFFIS_DEVICE_KEYBOARD);
        for (i = 0; i < 600; ++i) {
            enum oeffis_event_type type;
            struct pollfd fd;
            fd.fd = oeffis_get_fd(g_oeffis);
            fd.events = POLLIN;
            fd.revents = 0;
            if (poll(&fd, 1, 50) > 0) {
                oeffis_dispatch(g_oeffis);
                type = oeffis_get_event(g_oeffis);
                if (type == OEFFIS_EVENT_CONNECTED_TO_EIS) {
                    eis_fd = oeffis_get_eis_fd(g_oeffis);
                    if (ei_setup_backend_fd(g_ei, eis_fd) != 0)
                        goto fail;
                    break;
                }
                if (type == OEFFIS_EVENT_CLOSED ||
                    type == OEFFIS_EVENT_DISCONNECTED)
                    goto fail;
            }
        }
        if (g_ei == NULL)
            goto fail;
    }

    for (i = 0; i < 100 && !umacro_ei_has_devices(); ++i)
        umacro_ei_wait(50);
    if (!umacro_ei_has_devices())
        goto fail;
    return UMACRO_STATUS_OK;

fail:
    umacro_ei_platform_shutdown();
    return UMACRO_STATUS_ERROR;
}

void umacro_ei_platform_shutdown(void)
{
    if (g_seat != NULL) {
        g_seat = ei_seat_unref(g_seat);
    }
    if (g_pointer != NULL) {
        g_pointer = ei_device_unref(g_pointer);
    }
    if (g_absolute != NULL) {
        g_absolute = ei_device_unref(g_absolute);
    }
    if (g_keyboard != NULL) {
        g_keyboard = ei_device_unref(g_keyboard);
    }
    if (g_ei != NULL) {
        g_ei = ei_unref(g_ei);
    }
    if (g_oeffis != NULL) {
        g_oeffis = oeffis_unref(g_oeffis);
    }
    g_pointer_active = 0;
    g_absolute_active = 0;
    g_keyboard_active = 0;
    g_tracked_x = 0;
    g_tracked_y = 0;
}

umacro_status umacro_ei_platform_get_position(int32_t *x, int32_t *y)
{
    if (x == NULL || y == NULL)
        return UMACRO_STATUS_INVALID_ARGUMENT;
    umacro_ei_wait(0);
    *x = g_tracked_x;
    *y = g_tracked_y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_ei_platform_move_to(int32_t x, int32_t y)
{
    umacro_ei_wait(0);
    if (g_absolute != NULL && g_absolute_active) {
        struct ei_region *region = ei_device_get_region(g_absolute, 0);
        if (region == NULL)
            return UMACRO_STATUS_ERROR;
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        if (x >= (int32_t)ei_region_get_width(region))
            x = (int32_t)ei_region_get_width(region) - 1;
        if (y >= (int32_t)ei_region_get_height(region))
            y = (int32_t)ei_region_get_height(region) - 1;
        ei_device_pointer_motion_absolute(g_absolute, x, y);
        ei_device_frame(g_absolute, ei_now(g_ei));
    } else if (g_pointer != NULL && g_pointer_active) {
        double dx = (double)x - g_tracked_x;
        double dy = (double)y - g_tracked_y;
        ei_device_pointer_motion(g_pointer, dx, dy);
        ei_device_frame(g_pointer, ei_now(g_ei));
    } else {
        return UMACRO_STATUS_ERROR;
    }
    g_tracked_x = x;
    g_tracked_y = y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_ei_platform_move_by(int32_t dx, int32_t dy)
{
    int64_t next_x;
    int64_t next_y;
    umacro_ei_wait(0);
    next_x = (int64_t)g_tracked_x + dx;
    next_y = (int64_t)g_tracked_y + dy;
    if (next_x < INT32_MIN || next_x > INT32_MAX ||
        next_y < INT32_MIN || next_y > INT32_MAX)
        return UMACRO_STATUS_INVALID_ARGUMENT;
    if (g_absolute != NULL && g_absolute_active)
        return umacro_ei_platform_move_to((int32_t)next_x, (int32_t)next_y);
    if (g_pointer != NULL && g_pointer_active) {
        ei_device_pointer_motion(g_pointer, dx, dy);
        ei_device_frame(g_pointer, ei_now(g_ei));
        g_tracked_x = (int32_t)next_x;
        g_tracked_y = (int32_t)next_y;
        return UMACRO_STATUS_OK;
    }
    return UMACRO_STATUS_ERROR;
}

umacro_status umacro_ei_platform_button(umacro_mouse_button button, int down)
{
    static const uint32_t ei_buttons[] = {
        BTN_LEFT, BTN_RIGHT, BTN_MIDDLE, BTN_SIDE, BTN_EXTRA
    };
    struct ei_device *device =
        g_pointer != NULL && g_pointer_active
            ? g_pointer
            : g_absolute;
    if (device == NULL)
        return UMACRO_STATUS_ERROR;
    ei_device_button_button(device, ei_buttons[button], down != 0);
    ei_device_frame(device, ei_now(g_ei));
    return UMACRO_STATUS_OK;
}

umacro_status umacro_ei_platform_wheel(int delta)
{
    struct ei_device *device =
        g_pointer != NULL && g_pointer_active
            ? g_pointer
            : g_absolute;
    if (device == NULL)
        return UMACRO_STATUS_ERROR;
    ei_device_scroll_discrete(device, 0, delta * 120);
    ei_device_frame(device, ei_now(g_ei));
    return UMACRO_STATUS_OK;
}

umacro_status umacro_ei_platform_key_pressed(umacro_key key, int *pressed)
{
    (void)key;
    if (pressed == NULL)
        return UMACRO_STATUS_INVALID_ARGUMENT;
    *pressed = 0;
    return UMACRO_STATUS_NOT_SUPPORTED;
}

umacro_status umacro_ei_platform_get_key(umacro_key *key)
{
    if (key == NULL)
        return UMACRO_STATUS_INVALID_ARGUMENT;
    return UMACRO_STATUS_NOT_SUPPORTED;
}
