#include "fake_platform.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

int main(void)
{
    umacro_key key = UMACRO_KEY_NONE;
    int pressed = 0;

    if (umacro_mouse_move_to(10, 20, 0) !=
        UMACRO_STATUS_NOT_INITIALIZED) {
        return 1;
    }
    if (umacro_init() != UMACRO_STATUS_OK) {
        return 2;
    }
    if (umacro_mouse_move_to(10, 20, 0) != UMACRO_STATUS_OK ||
        fake_x != 10 || fake_y != 20) {
        return 3;
    }
    if (umacro_mouse_translate(0.0, 5, 0) != UMACRO_STATUS_OK ||
        fake_x != 15 || fake_y != 20) {
        return 4;
    }
    if (umacro_mouse_translate(NAN, 1, 0) !=
        UMACRO_STATUS_INVALID_ARGUMENT) {
        return 5;
    }
    if (umacro_mouse_translate(180.0, INT32_MIN, 0) !=
        UMACRO_STATUS_INVALID_ARGUMENT) {
        return 6;
    }
    if (umacro_mouse_move_to(35, 40, 8) != UMACRO_STATUS_OK ||
        fake_x != 35 || fake_y != 40 || fake_sleep_count != 2) {
        return 7;
    }
    if (umacro_mouse_wheel(UMACRO_WHEEL_UP, -1.0) !=
        UMACRO_STATUS_INVALID_ARGUMENT) {
        return 8;
    }
    if (umacro_mouse_wheel(UMACRO_WHEEL_DOWN, 2.0) !=
            UMACRO_STATUS_OK ||
        fake_wheel != -2) {
        return 9;
    }
    if (umacro_mouse_wheel(UMACRO_WHEEL_UP,
                            (double)UMACRO_MAX_WHEEL_NOTCHES) !=
            UMACRO_STATUS_OK ||
        fake_wheel != UMACRO_MAX_WHEEL_NOTCHES) {
        return 10;
    }
    if (umacro_mouse_wheel(UMACRO_WHEEL_UP,
                            (double)UMACRO_MAX_WHEEL_NOTCHES + 1.0) !=
            UMACRO_STATUS_INVALID_ARGUMENT ||
        fake_wheel != UMACRO_MAX_WHEEL_NOTCHES) {
        return 11;
    }
    if (umacro_mouse_click(UMACRO_MOUSE_X1) != UMACRO_STATUS_OK ||
        fake_button != UMACRO_MOUSE_X1 || fake_button_down != 0 ||
        fake_button_calls != 2) {
        return 12;
    }
    fake_key = UMACRO_KEY_LEFT_CONTROL;
    if (umacro_key_is_pressed(fake_key, &pressed) != UMACRO_STATUS_OK ||
        !pressed ||
        umacro_key_get_pressed(&key) != UMACRO_STATUS_OK ||
        key != fake_key) {
        return 13;
    }
    if (umacro_key_is_pressed(fake_key, NULL) !=
        UMACRO_STATUS_INVALID_ARGUMENT) {
        return 14;
    }
    pressed = 1;
    if (umacro_key_is_pressed((umacro_key)33, &pressed) !=
            UMACRO_STATUS_INVALID_ARGUMENT ||
        pressed != 1) {
        return 15;
    }
    umacro_shutdown();
    if (umacro_key_get_pressed(&key) != UMACRO_STATUS_NOT_INITIALIZED) {
        return 16;
    }
    return 0;
}
