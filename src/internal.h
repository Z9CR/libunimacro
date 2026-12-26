#ifndef UMACRO_INTERNAL_H
#define UMACRO_INTERNAL_H

#include <stdint.h>
#include <umacro/key.h>
#include <umacro/mouse.h>

umacro_status umacro_platform_init(void);
void umacro_platform_shutdown(void);
umacro_status umacro_platform_get_position(int32_t *x, int32_t *y);
umacro_status umacro_platform_move_to(int32_t x, int32_t y);
umacro_status umacro_platform_move_by(int32_t dx, int32_t dy);
umacro_status umacro_platform_button(umacro_mouse_button button, int down);
umacro_status umacro_platform_wheel(int delta);
umacro_status umacro_platform_key_pressed(umacro_key key, int *pressed);
umacro_status umacro_platform_get_key(umacro_key *key);
void umacro_platform_sleep(uint32_t milliseconds);

#if defined(UMACRO_HAVE_X11)
umacro_status umacro_x11_platform_init(void);
void umacro_x11_platform_shutdown(void);
umacro_status umacro_x11_platform_get_position(int32_t *x, int32_t *y);
umacro_status umacro_x11_platform_move_to(int32_t x, int32_t y);
umacro_status umacro_x11_platform_move_by(int32_t dx, int32_t dy);
umacro_status umacro_x11_platform_button(umacro_mouse_button button, int down);
umacro_status umacro_x11_platform_wheel(int delta);
umacro_status umacro_x11_platform_key_pressed(umacro_key key, int *pressed);
umacro_status umacro_x11_platform_get_key(umacro_key *key);
#endif

#if defined(UMACRO_HAVE_LIBEI)
umacro_status umacro_ei_platform_init(void);
void umacro_ei_platform_shutdown(void);
umacro_status umacro_ei_platform_get_position(int32_t *x, int32_t *y);
umacro_status umacro_ei_platform_move_to(int32_t x, int32_t y);
umacro_status umacro_ei_platform_move_by(int32_t dx, int32_t dy);
umacro_status umacro_ei_platform_button(umacro_mouse_button button, int down);
umacro_status umacro_ei_platform_wheel(int delta);
umacro_status umacro_ei_platform_key_pressed(umacro_key key, int *pressed);
umacro_status umacro_ei_platform_get_key(umacro_key *key);
#endif

#endif
