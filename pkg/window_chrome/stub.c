/* Weak fallbacks for native `blood build`/`blood test` binaries built without
 * an injected pure-Blood WindowHost. The pure-Blood hosts export strong
 * definitions of these symbols. */
#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
#define BLOODY_WEAK __attribute__((weak))
#else
#define BLOODY_WEAK
#endif

BLOODY_WEAK uint64_t blood_ui_set_window_chrome(uint64_t host, uint64_t enabled) {
    (void)host;
    (void)enabled;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_minimize(uint64_t host) {
    (void)host;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_zoom(uint64_t host) {
    (void)host;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_move_by(uint64_t host, float dx, float dy) {
    (void)host;
    (void)dx;
    (void)dy;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_drag_begin(uint64_t host) {
    (void)host;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_drag_step(uint64_t host) {
    (void)host;
    return 0u;
}

BLOODY_WEAK uint64_t blood_ui_window_drag_end(uint64_t host) {
    (void)host;
    return 0u;
}
