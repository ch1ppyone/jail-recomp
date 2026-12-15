#ifndef JAIL_TEXT_H
#define JAIL_TEXT_H
#include "gfx.h"
int jail_text_draw(const GfxDraw *draw, const GfxTarget *target, void (*emit)(const GfxDraw *));
void jail_text_flush(void (*emit)(const GfxDraw *));
#endif
