/* cc -Icore -Igfx tests/jail_slots_test.c -pthread -o /tmp/jail-slots-test */
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include "jail_create.h"
#include "jail_dialog.h"
#include "texpack.h"

static int modal;
int jail_create_state(void) { return JC_IDLE; }
int jail_dialog_view(JailDialog *out) { (void)out; return modal; }
static uint64_t display_frames(void) { return 100; }
uint64_t texpack_hash(const GfxTexture *t) {
    return t->data==1 ? 0x1C54580FBCD31724ULL : 0xFEC7C641147C5C0DULL;
}
typedef struct { float x,y,z; uint32_t colour; float u,v,pad[6]; } Vertex;
static Vertex vertices[4];
static uint16_t photo[192*71];
static void *guest(unsigned a) {
    if(a==1)return vertices;
    assert(a>=2 && a-2<sizeof photo);
    return (char *)photo+a-2;
}
#define G(a) guest(a)
enum { GLYPHS=1 };
static const wchar_t alphabet[]=L"Я";
#include "jail_slots_capture.h"

static void draw(int w,int h,int x,int y,int digit) {
    GfxDraw d={0};
    GfxTarget t={.width=960,.height=544};
    d.count=4; d.stride[0]=sizeof(Vertex); d.stream[0]=1;
    d.vprog=w==349?0x8132c318:0x8132b3a4; d.fprog=0x8132a9e0;
    d.tex[0]=(GfxTexture){.width=w,.height=h,.data=w==192?2:1,.format=0x05001000};
    vertices[0]=(Vertex){.x=x,.y=y,.u=digit*10.f/256};
    slots_draw(&d,&t,0);
}
static void page(int first,int selected,int rows) {
    draw(1024,32,15,9,0);
    draw(10,89,47,75+80*selected,0);
    for(int i=0;i<rows;i++){
        int y=i*80;
        draw(256,24,115,y+95,(first+i)/10);
        draw(256,24,135,y+95,(first+i)%10);
        if(!i) {
            draw(192,71,181,y+76,0);
            draw(16,20,95,y+120,0);
            draw(349,194,332,y+88,0);
        } else draw(128,72,181,y+76,0);
    }
    jail_slots_present();
}
int main(void) {
    JailSlots v;
    photo[192+1]=0xf800;
    page(8,0,4);
    assert(!jail_slots_view(NULL));
    page(8,0,5);
    assert(jail_slots_view(&v) && v.saving && v.rows[2].number==10);
    assert(v.rows[0].locked && v.rows[0].occupied && !v.rows[1].occupied);
    assert(!strcmp(v.rows[0].name,"Я") && v.rows[0].photo[1][1]==0xf800);
    jail_slots_click(v.serial,1,0x2000);
    assert(jail_slots_input(100,0)==64);
    page(8,1,5);
    assert(jail_slots_input(110,0)==0x2000);
    modal=1;
    page(8,1,5);
    assert(!jail_slots_view(NULL) && !jail_slots_input(111,0));
    modal=0;
    page(9,1,5);
    jail_slots_click(v.serial,1,0x2000);
    assert(!jail_slots_input(120,0));
    assert(jail_slots_view(&v));
    jail_slots_click(v.serial,2,0x2000);
    assert(!jail_slots_input(121,16) && !jail_slots_input(140,0));
    jail_slots_present();
    assert(!jail_slots_view(NULL));
    puts("JAIL slot capture, stale clicks and input OK");
}
