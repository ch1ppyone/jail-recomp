/* cc -std=c11 -Igfx tests/jail_hud_test.c -lm -o /tmp/jail_hud_test */
#include <assert.h>
#include <math.h>
#include "gfx.h"
static int spread;
static int settings_int(const char *key, int fallback) {
    (void)key; (void)fallback; return spread;
}
static float vertices[48];
#define G(address) vertices
#include "../gfx/jail_hud.h"
uint64_t display_frames(void) { return 12; }

typedef struct {float x,y,dx,dy;} Placement;
static Placement place(float k, int width, int height, int top, int particle) {
    GfxDraw d = {0};
    d.stride[0]=48; d.stream[0]=1; d.count=4;
    d.vprog=particle ? 0x8132a3a0 : 0x8132b3a4;
    d.tex[0].width=width; d.tex[0].height=height;
    vertices[1]=top; vertices[36]=960;
    float x=fminf(1,1/k), y=fminf(1,k);
    Placement p={x,y,(1-x)/2,(1-y)/2};
    jail_hud_place(&d,123,&p.x,&p.y,&p.dx,&p.dy);
    return p;
}
int main(void) {
    JailGauge gauge={0};
    assert(!jail_impact(&gauge,1,594));
    assert(jail_impact(&gauge,2,590));
    assert(!jail_impact(&gauge,3,560));
    assert(!jail_impact(&gauge,4,595));
    assert(!jail_impact(&gauge,100,400));
    assert(jail_impact(&gauge,101,382));
    assert(!jail_impact(&gauge,102,-1));
    assert(!jail_impact(&gauge,103,NAN));
    const float ratios[]={1, 16.f/9*544/960, 1.6f*544/960, 21.f/9*544/960, 2.4f*544/960,32.f/9*544/960};
    for (unsigned i=0; i<sizeof ratios/sizeof *ratios; ++i)
    for (spread=0; spread<=100; spread+=5) {
        float k=ratios[i];
        jail_hud_begin(k,123);
        vertices[37]=544;
        Placement panel=place(k,1024,128,427,0);
        float top=427.f/544, scale=fminf(1,k);
        assert(fabsf(panel.dy+panel.y*top-((1-scale)/2+scale*top))<1e-5f);
        assert(fabsf(panel.dy+panel.y-1)<1e-5f);
        vertices[37]=0;
        place(k,1024,240,0,0);
        jail_hud_begin(k,123);
        Placement name=place(k,256,64,5,0), hp=place(k,1024,40,8,0);
        Placement fx=place(k,224,140,0,1), icon=place(k,512,512,398,0);
        assert(fabsf(name.dx+name.x*220/960 - (hp.dx+hp.x*220/960))<1e-5f);
        assert(fx.x==hp.x && fx.dx==hp.dx && fx.dy==hp.dy);
        assert(fabsf(icon.dx+icon.x/2-.5f)<1e-5f && fabsf(icon.dy+icon.y/2-.5f)<1e-5f);
        assert(name.dx>=-1e-6f && name.dy>=-1e-6f);
        Placement blood=place(k,240,136,0,1);
        assert(blood.x==1 && blood.y==1);
        jail_hud_begin(k,321);
        Placement other=place(k,256,64,5,0);
        assert(other.dx==icon.dx && other.dy==icon.dy);
    }
}
