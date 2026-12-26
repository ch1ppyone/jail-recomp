#pragma once
#include <stdlib.h>
#include <string.h>
#include "settings.h"

static inline int jail_display(void) {
    const char *id = getenv("RECOMP_TITLE");
    return id && !strcmp(id, "PCSG00615");
}

enum { JAIL_ASPECT_COUNT = 6 };

static inline int jail_aspect_mode(int mode) {
    return mode >= 0 && mode < JAIL_ASPECT_COUNT ? mode : 2;
}

/* Shape of the output relative to the 960x544 canvas. Auto follows Retina
 * drawable pixels. Keep extreme window shapes within the supported range. */
static inline float jail_shape(int mode, unsigned w, unsigned h) {
    mode = jail_aspect_mode(mode);
    float ratio = 960.f / 544.f;
    if (mode == 0 && w && h) ratio = (float)w / h;
    if (mode == 2 || mode >= 4) ratio = 16.f / 9;
    if (mode == 3) ratio = 16.f / 10;
    if (ratio < 1.6f) ratio = 1.6f;
    if (ratio > 16.f/9) ratio = 16.f/9;
    return ratio * (544.f / 960);
}

/* Ultrawide presets change only the window. The centered game stays 16:9. */
static inline float jail_window_ratio(int mode) {
    if (mode == 4) return 21.f / 9;
    if (mode == 5) return 32.f / 9;
    return (960.f / 544.f) * jail_shape(mode,16,9);
}
