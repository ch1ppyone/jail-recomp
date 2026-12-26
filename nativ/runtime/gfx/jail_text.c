#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>
#include <math.h>
#include "rt.h"
#include "settings.h"
#include "jail_text.h"

enum { MAX_LINE = 128 };
typedef struct { float x, y, z; uint32_t colour; float u, v; uint8_t reserved[24]; } Vertex;
typedef struct { GfxDraw draw; Vertex vertices[4]; int cell; } Quad;
typedef void (*Emit)(const GfxDraw *);
extern uint32_t guest_alloc(uint32_t size, uint32_t align);
extern uint64_t display_frames(void);
static uint64_t panel_frame;
static struct {
    int checked, enabled, trace, length;
    uint32_t scratch;
    Quad line[MAX_LINE];
} text;

static int story_panel(const GfxDraw *d,const GfxTarget *target,Emit emit) {
    if(d->vprog!=0x8132b3a4 || d->count!=4 || d->stride[0]!=sizeof(Vertex) ||
       target->width!=960 || target->height!=544 ||
       !d->stream[0] || !d->indices || d->tex[0].width!=1024 || d->tex[0].height!=128)return 0;
    for(int i=0;i<4;i++)if((d->index_format?RD32(d->indices+4*i):RD16(d->indices+2*i))>=4)return 0;
    const Vertex *src=(const Vertex*)G(d->stream[0]);
    if(src->x!=0 || src->y!=427 || src[1].x!=960 || src[2].y!=538 || src[3].y!=538)return 0;
    panel_frame=display_frames();
    int opacity=settings_int("jail_panel",100);
    if(opacity>100)opacity=100;
    if(opacity<0)opacity=0;
    static uint32_t scratch;
    if(!scratch)scratch=guest_alloc(4*sizeof(Vertex),64);
    if(!scratch)return 0;
    Vertex *dst=(Vertex*)G(scratch);
    memcpy(dst,src,4*sizeof(Vertex));
    /* Keep the y=427 input anchor. End on the last texel centre so scaled
     * filtering never blends the six filled rows with transparent padding. */
    dst[2].y=dst[3].y=target->height;
    dst[2].v=dst[3].v=src[2].v-.5f/d->tex[0].height;
    for(int i=0;i<4;i++) dst[i].colour=(src[i].colour&0xffffffu)|((((src[i].colour>>24)*opacity+50)/100)<<24);
    GfxDraw copy=*d;
    copy.stream[0]=scratch;
    emit(&copy);
    return 1;
}

/* Stock Japanese dialogue uses two atlas sizes on the same line. Keep
 * the original textures, UVs and placement, and scale around line centre. */
enum { STOCK_GLYPH = -2 };
static void emit_stock_line(Emit emit, int count) {
    const Vertex *first = text.line[0].vertices;
    const float x = first->x, y = first->y + 12.f;
    float width = text.line[count-1].vertices[1].x - x;
    float sy = fminf(115, fmaxf(85, settings_int("jail_size",100))) * .01f;
    float sx = fminf(sy, (748.f-x) / fmaxf(width,1.f));
    for (int i=0; i<count; ++i) {
        Quad *q = &text.line[i];
        q->draw.stream[0] = text.scratch + (uint32_t)(i*sizeof q->vertices);
        Vertex *out = (Vertex *)G(q->draw.stream[0]);
        memcpy(out, q->vertices, sizeof q->vertices);
        for (int j=0; j<4; ++j) {
            out[j].x = x + (out[j].x-x)*sx;
            out[j].y = y + (out[j].y-y)*sy;
        }
        emit(&q->draw);
    }
}

void jail_text_flush(Emit emit) {
    if (text.length && text.line[0].cell == STOCK_GLYPH) {
        int count = text.length;
        text.length = 0;
        emit_stock_line(emit, count);
        return;
    }
}

static int cell_for(const GfxDraw *d, const GfxTarget *target) {
	if (d->fprog != 0x8132c160 || d->vprog != 0x8132c318 || d->count != 4 ||
	    d->prim != 0x0c000000 || d->stride[0] != sizeof(Vertex) || !d->stream[0] ||
	    target->width != 960 || target->height != 544 || d->tex[0].format != 0x95001000) return -1;
	if (!d->indices) return -1;
	for (unsigned i=0; i<4; ++i) {
		uint32_t ix=d->index_format ? RD32(d->indices+4*i) : RD16(d->indices+2*i);
		if (ix>=4) return -1;
	}
	const Vertex *v=(const Vertex *)G(d->stream[0]);
	const float height=v[2].y-v[0].y;
    if (v[0].x<0 || v[0].x>=960 || v[0].y<0 || v[0].y>529 ||
        height<15 || height>28 || v[1].y != v[0].y || v[2].x != v[0].x ||
	    v[3].x != v[1].x || v[3].y != v[2].y) return -1;
	const GfxTexture *t = &d->tex[0];
    if ((t->width==349 && t->height==194) || (t->width==700 && t->height==700)) {
        if (height!=24 || v->x<200 || v->x>=748 || v->y<432 || v->y>519 ||
            !panel_frame || panel_frame!=display_frames() || settings_int("jail_size",100)==100)
            return -1;
        if (!text.scratch) text.scratch = guest_alloc(MAX_LINE * 4 * sizeof(Vertex),64);
        return text.scratch ? STOCK_GLYPH : -1;
    }
    return -1;
}

#ifdef RECOMP_JAIL_TEXT
#include "jail_dialog_capture.h"
#endif
int jail_text_draw(const GfxDraw *d, const GfxTarget *target, Emit emit) {
	if (!text.checked) {
		const char *id = getenv("RECOMP_TITLE");
		text.enabled = id && !strcmp(id,"PCSG00615");
		text.trace = getenv("JAIL_TEXT_TRACE") != NULL;
		text.checked = 1;
	}
	if (!text.enabled) return 0;
	int cell = cell_for(d, target);
#ifdef RECOMP_JAIL_TEXT
	static int dialogs=-1;
	if (dialogs<0) dialogs=!getenv("RECOMP_STOCK_MENU") && !getenv("RECOMP_NO_MENU");
	if (dialogs) dialog_draw(d,target,cell);
#endif
	if (text.length) {
		const Vertex *last = text.line[text.length-1].vertices;
		if (cell==-1 || (cell==STOCK_GLYPH)!=(text.line[0].cell==STOCK_GLYPH) || text.length==MAX_LINE ||
		    ((const Vertex*)G(d->stream[0]))->y != last[0].y || ((const Vertex*)G(d->stream[0]))->colour != last[0].colour || fabsf(((const Vertex*)G(d->stream[0]))->x-last[1].x)>1.0f) jail_text_flush(emit);
	}
	if (cell==-1 && story_panel(d,target,emit))return 1;
	if (cell==-1) return 0;
	Quad *q = &text.line[text.length++];
	q->draw = *d;
	q->cell = cell;
	memcpy(q->vertices, G(d->stream[0]), sizeof(q->vertices));
	return 1;
}
