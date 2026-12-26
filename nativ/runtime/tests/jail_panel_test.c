/* cc -I../recompiler -Icore -Igfx tests/jail_panel_test.c -lm -o /tmp/jail-panel-test */
#include <assert.h>
#include "jail_text.c"

static _Alignas(64) uint8_t arena[512];
uint8_t *recomp_mem = arena;
static int opacity, draws;
uint64_t display_frames(void) { return 1; }
int settings_int(const char *key, int def) { return !strcmp(key,"jail_panel") ? opacity : def; }
uint32_t guest_alloc(uint32_t size,uint32_t align) {
    assert(size<=256 && align==64);
    return 256;
}

static void check(const GfxDraw *d) {
    const Vertex *v=(const Vertex *)G(d->stream[0]);
    for (int i=0;i<4;i++) {
        assert(v[i].y==(i<2 ? 427 : 544));
        assert(v[i].v==(i<2 ? 0 : 110.5f/128));
        assert((v[i].colour>>24)==(unsigned)(2*opacity));
    }
    draws++;
}

int main(void) {
    setenv("RECOMP_TITLE","PCSG00615",1);
    GfxTarget t={.width=960,.height=544};
    GfxDraw d={.vprog=0x8132b3a4,.count=4,.indices=8,.stream={64},.stride={sizeof(Vertex)}};
    d.tex[0]=(GfxTexture){.width=1024,.height=128};
    Vertex *v=(Vertex *)G(64);
    for(int i=0;i<4;i++) {
        ((uint16_t *)G(8))[i]=i;
        v[i]=(Vertex){.x=(i%2)*960,.y=i<2?427:538,.colour=0xc8ffffff,.v=i<2?0:111.f/128};
    }
    for(opacity=100;opacity>=0;opacity-=50) {
        assert(jail_text_draw(&d,&t,check));
        assert(v[2].y==538 && v[3].colour==0xc8ffffff);
    }
    t.height=512;
    assert(!jail_text_draw(&d,&t,check));
    t.height=544;
    v[0].y=0;
    assert(!jail_text_draw(&d,&t,check));
    assert(draws==3);
}
