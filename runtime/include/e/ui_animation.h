#ifndef SWAN_UI_ANIMATION_H
#define SWAN_UI_ANIMATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int64_t e_ui_animation_handle;

typedef enum e_ui_easing {
    SWAN_UI_EASE_LINEAR = 0,
    SWAN_UI_EASE_IN = 1,
    SWAN_UI_EASE_OUT = 2,
    SWAN_UI_EASE_IN_OUT = 3
} e_ui_easing;

/* Animations are deterministic and advance only when the host supplies elapsed time.
   Handles are process-local and must be destroyed when no longer needed. */
e_ui_animation_handle e_ui_animation_create(double from, double to,
                                                    double duration_ms, int32_t easing);
int64_t e_ui_animation_retarget(e_ui_animation_handle animation,
                                   double to, double duration_ms, int32_t easing);
double e_ui_animation_value(e_ui_animation_handle animation);
int64_t e_ui_animation_running(e_ui_animation_handle animation);
int64_t e_ui_animation_advance(double delta_ms);
int64_t e_ui_animation_cancel(e_ui_animation_handle animation);
int64_t e_ui_animation_destroy(e_ui_animation_handle animation);

#ifdef __cplusplus
}
#endif
#endif
