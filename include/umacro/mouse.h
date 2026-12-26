#ifndef UMACRO_MOUSE_H
#define UMACRO_MOUSE_H

#include <stdint.h>
#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum umacro_mouse_button {
    UMACRO_MOUSE_LEFT = 0,
    UMACRO_MOUSE_RIGHT = 1,
    UMACRO_MOUSE_MIDDLE = 2,
    UMACRO_MOUSE_X1 = 3,
    UMACRO_MOUSE_X2 = 4
} umacro_mouse_button;

typedef enum umacro_wheel_direction {
    UMACRO_WHEEL_UP = 0,
    UMACRO_WHEEL_DOWN = 1
} umacro_wheel_direction;

#define UMACRO_MAX_WHEEL_NOTCHES 1000

/* Move to screen coordinates (origin at the primary display's top-left).
 * time_ms == 0 performs an immediate move; otherwise movement is smoothed.
 */
umacro_status umacro_mouse_move_to(int32_t x, int32_t y,
                                     uint32_t time_ms);
umacro_status umacro_mouse_translate(double angle_degrees, int32_t distance,
                                       uint32_t time_ms);
umacro_status umacro_mouse_click(umacro_mouse_button button);
umacro_status umacro_mouse_press(umacro_mouse_button button);
umacro_status umacro_mouse_release(umacro_mouse_button button);
/* notches must be finite and between 0 and UMACRO_MAX_WHEEL_NOTCHES. */
umacro_status umacro_mouse_wheel(umacro_wheel_direction direction,
                                   double notches);

#ifdef __cplusplus
}
#endif

#endif
