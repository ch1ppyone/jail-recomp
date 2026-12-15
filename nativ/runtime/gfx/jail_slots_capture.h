/* Included by jail_text.c. Read the game's visible list at the frame boundary.
 * Only the guest reads and writes save files, including thumbnails and locks. */
#include "jail_slots.h"
#include "texpack.h"
static JailSlots building_slots, visible_slots;
static int slot_active, slot_photos, slot_numbers, slot_invalid;
static pthread_mutex_t slot_mu=PTHREAD_MUTEX_INITIALIZER;
static struct { int number; unsigned action,mask; uint64_t next,until,deadline; } slot_input;

static void slots_draw(const GfxDraw *d,const GfxTarget *target,int cell) {
    const GfxTexture *t=&d->tex[0];
    int w=t->width,h=t->height;
    if (!slot_active && (w!=1024 || h!=32)) return;
    if (target->width!=960 || target->height!=544 || d->count!=4 ||
        d->stride[0]!=sizeof(Vertex) || !d->stream[0]) return;
    const Vertex *p=(const Vertex*)G(d->stream[0]);
    int x=(int)p->x,y=(int)p->y;
    int sprite=d->vprog==0x8132b3a4 && d->fprog==0x8132a9e0;
    if (sprite && w==1024 && h==32 && x==15 && y==9) {
        uint64_t title=texpack_hash(t);
        if (title!=0x1C54580FBCD31724ULL && title!=0xFEC7C641147C5C0DULL) return;
        memset(&building_slots,0,sizeof building_slots);
        building_slots.saving=title==0x1C54580FBCD31724ULL;
        building_slots.selected=-1;
        slot_active=1;
        slot_photos=slot_numbers=slot_invalid=0;
        return;
    }
    if (!slot_active || y<72 || y>=472) return;
    int row=(y-72)/80;
    y-=80*row;
    JailSlot *s=&building_slots.rows[row];
    if (!sprite) {
        if (d->vprog!=0x8132c318 || x<330 || x>=777 || y<82 || y>104) return;
        slot_invalid=1; /* Preserve the original screen for unrecognized labels. */
    } else if (w==10 && h==89) building_slots.selected=row;
    else if (w==16 && h==20) s->locked=1;
    else if (x==181 && y==76 && ((w==128 && h==72)||(w==192 && h==71))) {
        slot_photos|=1<<row;
        s->occupied=w==192;
        if (s->occupied) {
            if (!t->data || t->format!=0x05001000) {slot_invalid=1;return;}
            for(int i=0;i<SLOT_H;i++)
                memcpy(s->photo[i],G(t->data+2*w*i),sizeof s->photo[i]);
        }
    } else if (w==256 && h==24) {
        /* Digits are drawn right to left, with separate separator sprites. */
        int digit=(int)(p->u*256+.5f)/10;
        if(digit<0 || digit>12)return;
        char c="0123456789#:/"[digit];
        if(y==95 && (x==115 || x==135) && digit<10) {
            s->number+=digit*(x==115?10:1);
            slot_numbers|=1<<(2*row+(x==135));
        } else if(x>=430 && x<=520) s->date[(x-430)/10]=c;
        else if(x>=560 && x<=630) s->time[(x-560)/10]=c;
        else if(x>=770 && x<=850) s->play[(x-770)/10]=c;
    }
}

void jail_slots_present(void) {
    static int previous;
    if (!slot_active && !previous) return;
    int valid=slot_active && !slot_invalid && slot_photos==(1<<SLOT_ROWS)-1 && slot_numbers==(1<<(2*SLOT_ROWS))-1 &&
              building_slots.selected>=0 && !jail_dialog_view(NULL) && jail_create_state()==JC_IDLE;
    for(int i=0;valid && i<SLOT_ROWS;i++)
        if (!building_slots.rows[i].number ||
            (i && building_slots.rows[i].number!=building_slots.rows[i-1].number+1)) valid=0;
    pthread_mutex_lock(&slot_mu);
    if (!valid || !previous || visible_slots.saving!=building_slots.saving ||
        visible_slots.rows[0].number!=building_slots.rows[0].number) {
        ++visible_slots.serial;
        memset(&slot_input,0,sizeof slot_input);
    }
    if(valid) {
        building_slots.serial=visible_slots.serial;
        visible_slots=building_slots;
    } else visible_slots.rows[0].number=0;
    pthread_mutex_unlock(&slot_mu);
    previous=valid;
    slot_active=0;
}

int jail_slots_view(JailSlots *out) {
    pthread_mutex_lock(&slot_mu);
    int ok=visible_slots.rows[0].number!=0;
    if(ok && out)*out=visible_slots;
    pthread_mutex_unlock(&slot_mu);
    return ok;
}
void jail_slots_click(unsigned serial,int row,unsigned action) {
    pthread_mutex_lock(&slot_mu);
    if (visible_slots.serial==serial && visible_slots.rows[0].number && row>=0 && row<SLOT_ROWS &&
        !slot_input.action && !slot_input.mask) {
        slot_input.action=action;
        slot_input.number=visible_slots.rows[row].number;
        slot_input.deadline=display_frames()+65;
    }
    pthread_mutex_unlock(&slot_mu);
}
unsigned jail_slots_input(uint64_t frame,unsigned physical) {
    pthread_mutex_lock(&slot_mu);
    if (physical || frame>slot_input.deadline) memset(&slot_input,0,sizeof slot_input);
    if (frame>=slot_input.until) slot_input.mask=0;
    if (slot_input.action && frame>=slot_input.next) {
        int n=visible_slots.rows[visible_slots.selected].number;
        if (n==slot_input.number) {
            slot_input.mask=slot_input.action;
            slot_input.action=0;
        } else slot_input.mask=n<slot_input.number?64:16;
        slot_input.until=frame+3;
        slot_input.next=frame+10;
    }
    unsigned result=slot_input.mask;
    pthread_mutex_unlock(&slot_mu);
    return result;
}
