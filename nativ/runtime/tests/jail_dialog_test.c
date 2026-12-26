/* cc -Icore -Igfx tests/jail_dialog_test.c -pthread -o /tmp/jail-dialog-test */
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

typedef struct { int width,height; } GfxTarget, GfxTexture;
typedef struct { float x,y,z; uint32_t colour; float uv[2],pad[6]; } Vertex;
typedef struct { int count,stride[1]; uint32_t vprog,fprog; Vertex *stream[1]; GfxTexture tex[1]; } GfxDraw;
#define G(addr) (addr)
static struct { int trace; } text;
static uint64_t frame;
static uint64_t display_frames(void) { return frame; }
#include "jail_dialog_capture.h"

static void draw(int w,int h,int x,int y,int cell,int active) {
    Vertex p[4]={0};
    p->x=x;p->y=y;p->colour=active?0xffffffff:0x7fffffff;p[3].x=x+w;
    GfxDraw d={4,{48},0x8132b3a4,0x8132a9e0,{p},{{w,h}}};
    if(w==349){d.vprog=0x8132c318;d.fprog=0x8132c160;}
    GfxTarget t={960,544};
    dialog_draw(&d,&t,cell);
}
static JailDialog show_message(const char *message,int count,int focus) {
    draw(968,256,0,204,-1,1);
    capture.bytes=snprintf(capture.text,sizeof capture.text,"%s",message);
    if(count==1) draw(280,64,322,274,-1,1);
    else for(int i=0;i<count;i++) draw(72,32,350+100*i,300,-1,i==focus);
    jail_dialog_present();
    JailDialog v={0};
    jail_dialog_view(&v);
    return v;
}
static JailDialog show(int count,int focus) {
    return show_message("Начать бой?",count,focus);
}
int main(void) {
    assert(!jail_dialog_view(NULL));
    JailDialog v=show(0,0);
    assert(v.message && v.message->topic==JD_FIGHT && !v.count);
    jail_dialog_click(v.serial,0);
    assert(!jail_dialog_input(0));
    v=show(1,0);
    assert(!v.question && v.count==1 && v.selected==0);
    jail_dialog_click(v.serial,0);
    assert(jail_dialog_input(1)==0x2000);
    v=show(3,0);
    assert(v.question && v.selected==0 && !jail_dialog_input(2));
    jail_dialog_click(v.serial,2);
    assert(jail_dialog_input(3)==32);
    assert(!jail_dialog_input(7));
    assert(show(3,1).serial==v.serial && jail_dialog_input(10)==32);
    assert(show(3,2).selected==2 && jail_dialog_input(17)==0x2000);
    show(2,1);
    jail_dialog_click(v.serial,1);
    assert(!jail_dialog_input(20));
    v=show(2,1);
    jail_dialog_click(v.serial,0);
    assert(jail_dialog_input(21)==128);
    jail_dialog_present();
    assert(!jail_dialog_view(NULL) && !jail_dialog_input(22));
    draw(968,256,0,204,-1,1);draw(349,194,413,234,-1,1);
    jail_dialog_present();
    assert(!jail_dialog_view(NULL));
    v=show_message("Отменить изменения?",2,1);
    assert(v.message && v.message->topic==JD_OPTIONS);
    jail_dialog_click(v.serial,1);
    show_message("Перезаписать файл?",2,1);
    assert(!jail_dialog_view(NULL) && !jail_dialog_input(25));
    show_message("Системные данные сохранены.",1,0);
    assert(!jail_dialog_view(NULL));
    show_message("Сохранить настройки?",2,0);
    assert(!jail_dialog_view(NULL));
    show_message("Загрузить файл?",2,0);
    assert(!jail_dialog_view(NULL));
    show_message("Save data created.",1,0);
    assert(!jail_dialog_view(NULL));
    puts("JAIL dialog capture and input OK");
}
