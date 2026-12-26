#ifndef UMACRO_KEY_HEADER_H
#define UMACRO_KEY_HEADER_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Key values follow the GLFW key numbering convention where practical. */
typedef enum umacro_key {
    UMACRO_KEY_NONE = 0,
    UMACRO_KEY_SPACE = 32,
    UMACRO_KEY_APOSTROPHE = 39,
    UMACRO_KEY_COMMA = 44,
    UMACRO_KEY_MINUS = 45,
    UMACRO_KEY_PERIOD = 46,
    UMACRO_KEY_SLASH = 47,
    UMACRO_KEY_0 = 48,
    UMACRO_KEY_1 = 49,
    UMACRO_KEY_2 = 50,
    UMACRO_KEY_3 = 51,
    UMACRO_KEY_4 = 52,
    UMACRO_KEY_5 = 53,
    UMACRO_KEY_6 = 54,
    UMACRO_KEY_7 = 55,
    UMACRO_KEY_8 = 56,
    UMACRO_KEY_9 = 57,
    UMACRO_KEY_SEMICOLON = 59,
    UMACRO_KEY_EQUAL = 61,
    UMACRO_KEY_A = 65,
    UMACRO_KEY_B = 66,
    UMACRO_KEY_C = 67,
    UMACRO_KEY_D = 68,
    UMACRO_KEY_E = 69,
    UMACRO_KEY_F = 70,
    UMACRO_KEY_G = 71,
    UMACRO_KEY_H = 72,
    UMACRO_KEY_I = 73,
    UMACRO_KEY_J = 74,
    UMACRO_KEY_K = 75,
    UMACRO_KEY_L = 76,
    UMACRO_KEY_M = 77,
    UMACRO_KEY_N = 78,
    UMACRO_KEY_O = 79,
    UMACRO_KEY_P = 80,
    UMACRO_KEY_Q = 81,
    UMACRO_KEY_R = 82,
    UMACRO_KEY_S = 83,
    UMACRO_KEY_T = 84,
    UMACRO_KEY_U = 85,
    UMACRO_KEY_V = 86,
    UMACRO_KEY_W = 87,
    UMACRO_KEY_X = 88,
    UMACRO_KEY_Y = 89,
    UMACRO_KEY_Z = 90,
    UMACRO_KEY_LEFT_BRACKET = 91,
    UMACRO_KEY_BACKSLASH = 92,
    UMACRO_KEY_RIGHT_BRACKET = 93,
    UMACRO_KEY_GRAVE = 96,
    UMACRO_KEY_ESCAPE = 256,
    UMACRO_KEY_ENTER = 257,
    UMACRO_KEY_TAB = 258,
    UMACRO_KEY_BACKSPACE = 259,
    UMACRO_KEY_INSERT = 260,
    UMACRO_KEY_DELETE = 261,
    UMACRO_KEY_RIGHT = 262,
    UMACRO_KEY_LEFT = 263,
    UMACRO_KEY_DOWN = 264,
    UMACRO_KEY_UP = 265,
    UMACRO_KEY_PAGE_UP = 266,
    UMACRO_KEY_PAGE_DOWN = 267,
    UMACRO_KEY_HOME = 268,
    UMACRO_KEY_END = 269,
    UMACRO_KEY_CAPS_LOCK = 280,
    UMACRO_KEY_SCROLL_LOCK = 281,
    UMACRO_KEY_NUM_LOCK = 282,
    UMACRO_KEY_PRINT_SCREEN = 283,
    UMACRO_KEY_PAUSE = 284,
    UMACRO_KEY_F1 = 290,
    UMACRO_KEY_F2 = 291,
    UMACRO_KEY_F3 = 292,
    UMACRO_KEY_F4 = 293,
    UMACRO_KEY_F5 = 294,
    UMACRO_KEY_F6 = 295,
    UMACRO_KEY_F7 = 296,
    UMACRO_KEY_F8 = 297,
    UMACRO_KEY_F9 = 298,
    UMACRO_KEY_F10 = 299,
    UMACRO_KEY_F11 = 300,
    UMACRO_KEY_F12 = 301,
    UMACRO_KEY_KP_0 = 320,
    UMACRO_KEY_KP_1 = 321,
    UMACRO_KEY_KP_2 = 322,
    UMACRO_KEY_KP_3 = 323,
    UMACRO_KEY_KP_4 = 324,
    UMACRO_KEY_KP_5 = 325,
    UMACRO_KEY_KP_6 = 326,
    UMACRO_KEY_KP_7 = 327,
    UMACRO_KEY_KP_8 = 328,
    UMACRO_KEY_KP_9 = 329,
    UMACRO_KEY_KP_DECIMAL = 330,
    UMACRO_KEY_KP_DIVIDE = 331,
    UMACRO_KEY_KP_MULTIPLY = 332,
    UMACRO_KEY_KP_SUBTRACT = 333,
    UMACRO_KEY_KP_ADD = 334,
    UMACRO_KEY_KP_ENTER = 335,
    UMACRO_KEY_KP_EQUAL = 336,
    UMACRO_KEY_LEFT_SHIFT = 340,
    UMACRO_KEY_LEFT_CONTROL = 341,
    UMACRO_KEY_LEFT_ALT = 342,
    UMACRO_KEY_LEFT_SUPER = 343,
    UMACRO_KEY_RIGHT_SHIFT = 344,
    UMACRO_KEY_RIGHT_CONTROL = 345,
    UMACRO_KEY_RIGHT_ALT = 346,
    UMACRO_KEY_RIGHT_SUPER = 347,
    UMACRO_KEY_MENU = 348
} umacro_key;

/* Reports one currently held key, or UMACRO_KEY_NONE if none are held.
 * When multiple keys are held, the returned key follows a backend-defined
 * scan order. `key` must not be NULL.
 */
umacro_status umacro_key_get_pressed(umacro_key *key);

/* Sets *pressed to 1 if key is currently held, otherwise 0.
 * `pressed` must not be NULL.
 */
umacro_status umacro_key_is_pressed(umacro_key key, int *pressed);

#ifdef __cplusplus
}
#endif

#endif
