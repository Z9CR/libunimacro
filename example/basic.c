#include <stdio.h>

#include <umacro/key.h>
#include <umacro/mouse.h>

static int report_error(const char *operation, umacro_status status)
{
    if (status == UMACRO_STATUS_OK) {
        return 0;
    }
    fprintf(stderr, "%s failed (status %d)\n", operation, (int)status);
    return 1;
}

int main(void)
{
    umacro_key key;
    umacro_status status;
    int pressed;
    int result = 1;

    status = umacro_init();
    if (report_error("umacro_init", status)) {
#if defined(__APPLE__)
        fprintf(stderr,
                "Grant Accessibility permission to this app in System "
                "Settings > Privacy & Security > Accessibility, then relaunch "
                "it.\n");
#elif defined(__linux__)
        fprintf(stderr,
                "On Wayland, ensure this process can access /dev/uinput "
                "(typically by running it as root).\n");
#endif
        return result;
    }

    if (report_error("umacro_mouse_move_to",
                     umacro_mouse_move_to(500, 300, 250)) ||
        report_error("umacro_mouse_click",
                     umacro_mouse_click(UMACRO_MOUSE_LEFT)) ||
        report_error("umacro_mouse_wheel",
                     umacro_mouse_wheel(UMACRO_WHEEL_UP, 1.0))) {
        goto cleanup;
    }

    if (report_error("umacro_key_get_pressed",
                     umacro_key_get_pressed(&key)) ||
        report_error("umacro_key_is_pressed",
                     umacro_key_is_pressed(UMACRO_KEY_LEFT_CONTROL,
                                            &pressed))) {
        goto cleanup;
    }

    printf("A currently held key: %d; left Ctrl pressed: %s\n", (int)key,
           pressed ? "yes" : "no");
    result = 0;

cleanup:
    umacro_shutdown();
    return result;
}
