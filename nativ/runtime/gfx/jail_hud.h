#pragma once
/* Per-scene layout for PCSG00615. Keep the 960x544 input grid and animated
 * attack groups together. Anchor only screen-space layers of known scenes. */
typedef struct { int battle, title, gauge; float spread; } JailHud;
typedef struct { uint64_t frame,fall; float width; } JailGauge;
static inline int jail_impact(JailGauge *g,uint64_t f,float width){
    if(!(width>=0 && width<=596))return 0;
    int moving=width<g->width && f>g->frame && f-g->frame<=3;
    int hit=moving && (!g->fall || f-g->fall>6);
    if(moving)g->fall=f;
    g->frame=f; g->width=width;
    return hit;
}
static JailHud jail_hud;
static uint32_t arena_target;
static uint64_t arena_until;
extern uint64_t display_frames(void);

static void jail_hud_begin(float k, uint32_t target) {
    jail_hud = (JailHud){0};
    /* Effects split one combat frame across several render passes. */
    jail_hud.battle = target && target==arena_target && display_frames() <= arena_until;
    if (k != 1.f)
        jail_hud.spread = .01f * fminf(100, fmaxf(0, settings_int("jail_hud", 100)));
}

static void jail_gauge(float sx, float sy, float *x, float *dx, float *dy) {
    const float origin = jail_hud.gauge==2 ? 340.f : 220.f;
    const float extra = 2*sx*960/596;
    *dx -= sx + extra*origin/960;
    *x += extra;
    *dy += jail_hud.gauge==2 ? sy : -sy;
}

static void jail_hud_place(const GfxDraw *d, uint32_t target, float *x, float *y, float *dx, float *dy) {
    const GfxTexture *t = &d->tex[0];
    const int w=t->width, h=t->height;
    /* Save/load and settings tint the right edge with a separate moving
     * gradient. The gallery stamp needs clearance after translation. */
    if ((w==968 && h==256) || (w==962 && h==118)) {
        /* Only the colour band spans the screen. Its prompt and buttons
         * are independent draws, centred inside the safe area. */
        *x=1; *dx=0;
        return;
    }
    if (h==1088 && (w==340 || w==512)) {
        *dx=1-*x;
        *y=1; *dy=0;
        return;
    }
    if (w==137 && h==66 && d->vprog==0x8132b3a4) {
        *dx += *x * 84.f/960;
        return;
    }
    if (d->stride[0] != 48 || !d->stream[0]) return;
    const int quad = d->vprog == 0x8132b3a4 && d->count == 4;
    const float *v = (const float *)G(d->stream[0]);
    if (quad && *y<1 && w==1024 && h==128 && v[0]==0 && v[1]==427 && v[37]==544) {
        /* On taller screens keep the top aligned with the dialogue text,
         * distributing the lower margin over the whole panel texture. */
        *y += *dy * 544.f / (544.f - v[1]);
        *dy = 1.f - *y;
        return;
    }
    if (quad && w==1024 && h==240 && v[0]==0 && v[36]==960) {
        jail_hud.battle=1;
        arena_target=target;
        arena_until=display_frames()+2;
    }
    if (quad && w==960 && h==46 && v[0]==0 && v[36]==960) jail_hud.title=1;

    const float sx = *dx*jail_hud.spread, sy = *dy*jail_hud.spread;
    if (jail_hud.title) {
        if (quad && w==122 && h==31) *dx += sx*.8f;
        if (d->vprog==0x8132c318 && v[0]<480 && v[1]>280) *dx -= sx*.8f;
        return;
    }
    if (!jail_hud.battle) return;
    if (d->vprog == 0x8132a3a0) {
        /* The damage burst follows the fill of the last submitted HP bar. */
        if (jail_hud.gauge && ((w==224 && h==140) || (w==144 && h==36))) {
            jail_gauge(sx,sy,x,dx,dy);
            return;
        }
        /* Full-canvas damage overlays and the particles along their edges. */
        if ((w==240 && h==136) || (w==136 && h==136) || (w==960 && h==100)) {
            *x=*y=1; *dx=*dy=0;
        }
        return;
    }
    if (!quad) return;
    if (w==1024 && h==240) {
        /* The lower strip includes the command caption at the right. */
        if (v[1]>200) { *dx += sx; *dy += sy; }
        else *dy -= sy;
    } else if ((w==256 && h==64) || (w==478 && h==237) ||
               (w==512 && (h==160 || h==72))) {
        *dx -= sx;
        *dy += v[1]>300 ? sy : -sy;
    } else if (w==1024 && h==40) {
        /* Keep the same transform for the gauge, its fill and damage lag.
         * The left end follows the name, the right end follows the far edge. */
        jail_hud.gauge = v[1]>300 ? 2 : 1;
        jail_gauge(sx,sy,x,dx,dy);
    } else if (w==1024 && h==600) {
        /* Attack cut-in: the top edge of its portrait is already cropped. */
        *dy = 0;
    } else if ((w==1024 && h==64) || (w==512 && h==40)) {
        *dx += sx;
    }
}
