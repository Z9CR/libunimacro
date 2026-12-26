#include "fake_platform.h"
#include "internal.h"

int32_t fake_x;
int32_t fake_y;
int fake_button;
int fake_button_down;
int fake_button_calls;
int fake_wheel;
int fake_sleep_count;
umacro_key fake_key = UMACRO_KEY_NONE;

umacro_status umacro_platform_init(void)
{
    fake_x = 0;
    fake_y = 0;
    fake_button_calls = 0;
    return UMACRO_STATUS_OK;
}

void umacro_platform_shutdown(void)
{
}

umacro_status umacro_platform_get_position(int32_t *x, int32_t *y)
{
    *x = fake_x;
    *y = fake_y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_to(int32_t x, int32_t y)
{
    fake_x = x;
    fake_y = y;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_move_by(int32_t dx, int32_t dy)
{
    fake_x += dx;
    fake_y += dy;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_button(umacro_mouse_button button, int down)
{
    fake_button = button;
    fake_button_down = down;
    ++fake_button_calls;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_wheel(int delta)
{
    fake_wheel = delta;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_key_pressed(umacro_key key, int *pressed)
{
    *pressed = key == fake_key;
    return UMACRO_STATUS_OK;
}

umacro_status umacro_platform_get_key(umacro_key *key)
{
    *key = fake_key;
    return UMACRO_STATUS_OK;
}

void umacro_platform_sleep(uint32_t milliseconds)
{
    if (milliseconds > 0U) {
        ++fake_sleep_count;
    }
}
