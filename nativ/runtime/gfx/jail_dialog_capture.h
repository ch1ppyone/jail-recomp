/* Included by jail_text.c. Observe the shared JAIL panel before font
 * substitution. Keep original draws intact for stock UI and unknown fonts. */
#include "jail_dialog.h"
#include "jail_create.h"
#include <pthread.h>
static struct {
    JailDialog view;
    int collecting, invalid, y, bytes, alpha, x;
} capture;
static pthread_mutex_t dialog_mu = PTHREAD_MUTEX_INITIALIZER;
static JailDialog shown;
static struct { int target; unsigned mask; uint64_t until, next, expires; } click = { .target=-1 };

static void dialog_draw(const GfxDraw *d, const GfxTarget *target, int cell) {
    if (target->width!=960 || target->height!=544 || d->count!=4 ||
        d->stride[0]!=sizeof(Vertex) || !d->stream[0]) return;
    const GfxTexture *t=&d->tex[0];
    const int w=t->width,h=t->height;
    const Vertex *p=(const Vertex*)G(d->stream[0]);
    const int sprite=d->vprog==0x8132b3a4 && d->fprog==0x8132a9e0;
    if (sprite && ((w==968 && h==256) || (w==962 && h==118)) &&
        p->x<=1 && p[3].x>=959 && p->y>=80 && p->y<275) {
        memset(&capture,0,sizeof capture);
        capture.collecting=1;
        capture.view.selected=-1;
        return;
    }
    if (!capture.collecting || capture.invalid) return;
    JailDialog *v=&capture.view;
    if (sprite && w==280 && h==64) {
        v->count=1; v->selected=0;
    } else if (sprite && ((w==72 && h==32)||(w==69 && h==25)||(w==46 && h==24))) {
        int alpha=p->colour>>24;
        if (v->count==3 || (v->count && p->x<=capture.x)) { capture.invalid=1; return; }
        capture.x=(int)p->x;
        if (alpha>capture.alpha) { capture.alpha=alpha; v->selected=v->count; }
        v->count++; v->question=1;
    } else if (d->vprog==0x8132c318 && d->fprog==0x8132c160 && !v->count) {
        capture.invalid=1; /* Let the game draw text from its own atlas. */
    }
}

void jail_dialog_present(void) {
    if (!capture.collecting && !shown.text[0]) return;
    JailDialog *v=&capture.view;
    while (capture.bytes && v->text[capture.bytes-1]==' ') v->text[--capture.bytes]=0;
    if (!capture.collecting || capture.invalid || jail_create_state()!=JC_IDLE ||
        (v->question && (v->count<2 || v->selected<0))) *v=(JailDialog){0};
    if (!v->text[0]) *v=(JailDialog){0};
    pthread_mutex_lock(&dialog_mu);
    v->serial=shown.serial;
    if (shown.count!=v->count || strcmp(shown.text,v->text)) {
        ++v->serial;
        click.target=-1; click.mask=0; click.next=0;
        if (text.trace && v->text[0]) fprintf(stderr,"JAIL dialog [%d]: %s\n",v->count,v->text);
    }
    shown=*v;
    pthread_mutex_unlock(&dialog_mu);
    capture.collecting=0;
}
int jail_dialog_view(JailDialog *out) {
    pthread_mutex_lock(&dialog_mu);
    int visible=shown.text[0]!=0;
    if (visible && out) *out=shown;
    pthread_mutex_unlock(&dialog_mu);
    return visible;
}
void jail_dialog_click(unsigned serial, int index) {
    pthread_mutex_lock(&dialog_mu);
    if (shown.serial==serial && shown.text[0] && index>=0 && index<shown.count && click.target<0) {
        click.target=index;
        click.expires=display_frames()+40;
    }
    pthread_mutex_unlock(&dialog_mu);
}
unsigned jail_dialog_input(uint64_t frame) {
    pthread_mutex_lock(&dialog_mu);
    if (frame>=click.until) click.mask=0;
    if (frame>click.expires) click.target=-1;
    if (click.target>=0 && frame>=click.next) {
        if (shown.selected==click.target) { click.mask=0x2000; click.target=-1; }
        else click.mask=click.target>shown.selected ? 32 : 128;
        click.until=frame+3; click.next=frame+7;
    }
    unsigned mask=click.mask;
    pthread_mutex_unlock(&dialog_mu);
    return mask;
}
