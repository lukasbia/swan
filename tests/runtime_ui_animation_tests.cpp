#include "e/ui_animation.h"
#include "e/runtime.h"

#include <cassert>
#include <cmath>

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main() {
    assert(e_ui_animation_create(0, 1, -1, SWAN_UI_EASE_LINEAR) == 0);
    assert(e_ui_animation_create(0, 1, 100, 99) == 0);
    const auto linear = e_ui_animation_create(0, 100, 100, SWAN_UI_EASE_LINEAR);
    assert(linear && near(e_ui_animation_value(linear), 0));
    assert(e_ui_animation_running(linear));
    assert(e_ui_animation_advance(25));
    assert(near(e_ui_animation_value(linear), 25));
    assert(e_ui_animation_advance(25));
    assert(near(e_ui_animation_value(linear), 50));

    // Retargeting starts at the currently sampled value (no discontinuity).
    assert(e_ui_animation_retarget(linear, 0, 100, SWAN_UI_EASE_LINEAR));
    assert(near(e_ui_animation_value(linear), 50));
    assert(e_ui_animation_advance(50));
    assert(near(e_ui_animation_value(linear), 25));
    assert(e_ui_animation_advance(1000));
    assert(near(e_ui_animation_value(linear), 0));
    assert(!e_ui_animation_running(linear));

    const auto easeIn = e_ui_animation_create(0, 1, 100, SWAN_UI_EASE_IN);
    const auto easeOut = e_ui_animation_create(0, 1, 100, SWAN_UI_EASE_OUT);
    assert(easeIn && easeOut);
    assert(e_ui_animation_advance(50));
    assert(near(e_ui_animation_value(easeIn), 0.25));
    assert(near(e_ui_animation_value(easeOut), 0.75));

    const auto immediate = e_ui_animation_create(2, 8, 0, SWAN_UI_EASE_IN_OUT);
    assert(immediate && near(e_ui_animation_value(immediate), 8));
    assert(!e_ui_animation_running(immediate));
    assert(e_ui_animation_cancel(easeIn));
    assert(!e_ui_animation_running(easeIn));
    assert(!e_ui_animation_advance(-1));
    assert(!e_ui_animation_advance(NAN));

    assert(e_ui_animation_destroy(linear));
    assert(e_ui_animation_destroy(easeIn));
    assert(e_ui_animation_destroy(easeOut));
    assert(e_ui_animation_destroy(immediate));
    assert(!e_ui_animation_destroy(linear));
    assert(!e_ui_animation_running(linear));

    SwanRuntimeContext* deniedUi = e_runtime_create(nullptr);
    assert(deniedUi);
    e_runtime_set_current(deniedUi);
    assert(e_ui_animation_create(0.0, 1.0, 100.0, SWAN_UI_EASE_LINEAR) == 0);
    SwanRuntimeError error{};
    assert(e_runtime_get_error(deniedUi, &error));
    assert(error.kind == SWAN_RUNTIME_ERROR_CAPABILITY);
    e_runtime_set_current(nullptr);
    e_runtime_destroy(deniedUi);

    SwanRuntimeConfig config{};
    config.capabilities = SWAN_CAPABILITY_UI;
    SwanRuntimeContext* allowedUi = e_runtime_create(&config);
    assert(allowedUi);
    e_runtime_set_current(allowedUi);
    const auto permitted = e_ui_animation_create(0.0, 1.0, 100.0, SWAN_UI_EASE_LINEAR);
    assert(permitted != 0);
    assert(e_ui_animation_running(permitted));
    e_runtime_set_current(nullptr);
    e_runtime_destroy(allowedUi);
    assert(!e_ui_animation_running(permitted));
    return 0;
}
