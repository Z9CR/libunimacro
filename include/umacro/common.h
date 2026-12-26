#ifndef UMACRO_COMMON_H
#define UMACRO_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

typedef enum umacro_status {
    UMACRO_STATUS_OK = 0,
    UMACRO_STATUS_ERROR = 1,
    UMACRO_STATUS_NOT_INITIALIZED = 2,
    UMACRO_STATUS_INVALID_ARGUMENT = 3,
    UMACRO_STATUS_NOT_SUPPORTED = 4
} umacro_status;

/* Initialize the OS input backend. Call before any mouse or key operation.
 * The call may be repeated after shutdown; repeated calls while initialized
 * succeed without acquiring extra resources.
 */
umacro_status umacro_init(void);

/* Close OS handles acquired by umacro_init(). Safe to call more than once.
 */
void umacro_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
