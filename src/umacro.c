#include "internal.h"

#include <limits.h>
#include <math.h>
#include <stddef.h>

static int g_library_initialized = 0;

static int umacro_is_valid_key(umacro_key key)
{
    return key == UMACRO_KEY_SPACE || key == UMACRO_KEY_APOSTROPHE ||
           (key >= UMACRO_KEY_COMMA && key <= UMACRO_KEY_SLASH) ||
           (key >= UMACRO_KEY_0 && key <= UMACRO_KEY_9) ||
           key == UMACRO_KEY_SEMICOLON || key == UMACRO_KEY_EQUAL ||
           (key >= UMACRO_KEY_A && key <= UMACRO_KEY_Z) ||
           (key >= UMACRO_KEY_LEFT_BRACKET &&
            key <= UMACRO_KEY_RIGHT_BRACKET) ||
           key == UMACRO_KEY_GRAVE ||
           (key >= UMACRO_KEY_ESCAPE && key <= UMACRO_KEY_END) ||
           (key >= UMACRO_KEY_CAPS_LOCK && key <= UMACRO_KEY_PAUSE) ||
           (key >= UMACRO_KEY_F1 && key <= UMACRO_KEY_F12) ||
           (key >= UMACRO_KEY_KP_0 && key <= UMACRO_KEY_KP_EQUAL) ||
           (key >= UMACRO_KEY_LEFT_SHIFT && key <= UMACRO_KEY_MENU);
}

umacro_status umacro_init(void)
{
    umacro_status status;

    if (g_library_initialized) {
        return UMACRO_STATUS_OK;
    }
    status = umacro_platform_init();
    if (status == UMACRO_STATUS_OK) {
        g_library_initialized = 1;
    }
    return status;
}

void umacro_shutdown(void)
{
    if (g_library_initialized) {
        umacro_platform_shutdown();
        g_library_initialized = 0;
    }
}

umacro_status umacro_mouse_move_to(int32_t x, int32_t y, uint32_t time_ms)
{
    int32_t start_x;
    int32_t start_y;
    uint32_t frames;
    uint32_t i;
    umacro_status status;

    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (time_ms == 0) {
        return umacro_platform_move_to(x, y);
    }
    status = umacro_platform_get_position(&start_x, &start_y);
    if (status != UMACRO_STATUS_OK) {
        return status;
    }
    frames = time_ms / 4U;
    if (frames == 0U) {
        frames = 1U;
    }
    for (i = 1U; i <= frames; ++i) {
        double t = (double)i / (double)frames;
        int32_t next_x = (int32_t)((double)start_x +
                                   ((double)x - start_x) * t);
        int32_t next_y = (int32_t)((double)start_y +
                                   ((double)y - start_y) * t);
        status = umacro_platform_move_to(next_x, next_y);
        if (status != UMACRO_STATUS_OK) {
            return status;
        }
        umacro_platform_sleep(4U);
    }
    return umacro_platform_move_to(x, y);
}

umacro_status umacro_mouse_translate(double angle_degrees, int32_t distance,
                                       uint32_t time_ms)
{
    double dx;
    double dy;
    double rounded_dx;
    double rounded_dy;
    double previous_x = 0.0;
    double previous_y = 0.0;
    uint32_t frames;
    uint32_t i;
    const double radians = angle_degrees * 3.14159265358979323846 / 180.0;

    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (!isfinite(angle_degrees)) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    dx = cos(radians) * distance;
    dy = sin(radians) * distance;
    rounded_dx = round(dx);
    rounded_dy = round(dy);
    if (rounded_dx < (double)INT32_MIN || rounded_dx > (double)INT32_MAX ||
        rounded_dy < (double)INT32_MIN || rounded_dy > (double)INT32_MAX) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    if (time_ms == 0U) {
        return umacro_platform_move_by((int32_t)rounded_dx,
                                        (int32_t)rounded_dy);
    }
    frames = time_ms / 4U;
    if (frames == 0U) {
        frames = 1U;
    }
    for (i = 1U; i <= frames; ++i) {
        double current_x =
            round(rounded_dx * (double)i / (double)frames);
        double current_y =
            round(rounded_dy * (double)i / (double)frames);
        int32_t step_x = (int32_t)(current_x - previous_x);
        int32_t step_y = (int32_t)(current_y - previous_y);
        umacro_status status = umacro_platform_move_by(step_x, step_y);
        if (status != UMACRO_STATUS_OK) {
            return status;
        }
        previous_x = current_x;
        previous_y = current_y;
        umacro_platform_sleep(4U);
    }
    return UMACRO_STATUS_OK;
}

umacro_status umacro_mouse_click(umacro_mouse_button button)
{
    umacro_status status = umacro_mouse_press(button);
    if (status != UMACRO_STATUS_OK) {
        return status;
    }
    return umacro_mouse_release(button);
}

umacro_status umacro_mouse_press(umacro_mouse_button button)
{
    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (button < UMACRO_MOUSE_LEFT || button > UMACRO_MOUSE_X2) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    return umacro_platform_button(button, 1);
}

umacro_status umacro_mouse_release(umacro_mouse_button button)
{
    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (button < UMACRO_MOUSE_LEFT || button > UMACRO_MOUSE_X2) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    return umacro_platform_button(button, 0);
}

umacro_status umacro_mouse_wheel(umacro_wheel_direction direction,
                                   double notches)
{
    int delta;
    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if ((direction != UMACRO_WHEEL_UP && direction != UMACRO_WHEEL_DOWN) ||
        !isfinite(notches) || notches < 0.0 ||
        notches > (double)UMACRO_MAX_WHEEL_NOTCHES) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    if (notches == 0.0) {
        return UMACRO_STATUS_OK;
    }
    delta = (int)round(notches);
    if (delta == 0) {
        delta = notches > 0.0 ? 1 : -1;
    }
    if (direction == UMACRO_WHEEL_DOWN) {
        delta = -delta;
    }
    return umacro_platform_wheel(delta);
}

umacro_status umacro_key_get_pressed(umacro_key *key)
{
    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (key == NULL) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    return umacro_platform_get_key(key);
}

umacro_status umacro_key_is_pressed(umacro_key key, int *pressed)
{
    if (!g_library_initialized) {
        return UMACRO_STATUS_NOT_INITIALIZED;
    }
    if (pressed == NULL || !umacro_is_valid_key(key)) {
        return UMACRO_STATUS_INVALID_ARGUMENT;
    }
    return umacro_platform_key_pressed(key, pressed);
}
