/* cc -Icore tests/jail_display_test.c -o /tmp/jail-display-test */
#include <assert.h>
#include <math.h>
#include "jail_display.h"

static void check(int mode, unsigned width, unsigned height, float expected) {
    float ratio = jail_shape(mode, width, height) * (960.f / 544.f);
    assert(fabsf(ratio - expected) < .00001f);
}

int main(void) {
    assert(fabsf(jail_window_ratio(0) - 16.f/9) < .00001f);
    assert(fabsf(jail_window_ratio(1) - 960.f/544) < .00001f);
    assert(fabsf(jail_window_ratio(2) - 16.f/9) < .00001f);
    assert(fabsf(jail_window_ratio(3) - 16.f/10) < .00001f);
    assert(fabsf(jail_window_ratio(4) - 21.f/9) < .00001f);
    assert(fabsf(jail_window_ratio(5) - 32.f/9) < .00001f);
    check(0, 0, 0, 960.f / 544);
    check(0, 1680, 720, 16.f / 9);
    check(0, 5120, 1440, 16.f / 9);
    check(0, 1920, 1200, 16.f / 10);
    check(1, 3440, 1440, 960.f / 544);
    check(2, 3440, 1440, 16.f / 9);
    check(3, 3440, 1440, 16.f / 10);
    for (int mode = 4; mode <= 5; ++mode) {
        assert(jail_aspect_mode(mode) == mode);
        check(mode, 0, 0, 16.f / 9);
        check(mode, 3440, 1440, 16.f / 9);
    }
    assert(jail_aspect_mode(-1) == 2);
    assert(jail_aspect_mode(6) == 2);
    assert(fabsf(jail_window_ratio(6) - 16.f/9) < .00001f);
    return 0;
}
