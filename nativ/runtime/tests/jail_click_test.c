#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <pthread.h>
static pthread_mutex_t pc_lock=PTHREAD_MUTEX_INITIALIZER;
static uint64_t frame;
static uint64_t display_frames(void){return frame;}
#include "../ui/jail_click.h"
static void cursor(int w,int h,int x,int y){
    jail_pc_sprite(frame,w,h,x,y,0xffffffff,0);
}
int main(void){
    frame=10;
    cursor(1024,128,0,427);
    pc_click(0,0,3);
    assert(pc_input()==0x1000);
    frame+=10;
    cursor(825,16,68,370);
    cursor(390,18,678,522);
    pc_click(0,0,5);
    assert(pc_input()==0x2000);
    pc_cancel();
    frame=100;
    cursor(512,512,189,398);
    pc_click(510,450,1);
    for(int i=1;i<=3;i++){
        assert(pc_input()==32);
        frame+=3;
        assert(!pc_input());
        frame+=4;
        cursor(512,512,189+90*i,398);
    }
    assert(pc_input()==0x2000);
    frame+=7;
    cursor(512,512,459,398);
    pc_click(240,450,1);
    assert(pc_input()==128);
    frame+=7;
    cursor(72,32,393,297);
    assert(pc_input()==0);
    pc_click(528,310,1);
    assert(pc_input()==32);
    frame+=7;
    cursor(72,32,493,297);
    assert(pc_input()==0x2000);
    frame+=7;
    cursor(1024,64,230,180);
    cursor(21,20,675,183);
    pc_click(710,193,1);
    assert(pc_input()==32);
    frame+=7;
    cursor(1024,64,230,180);
    cursor(21,20,718,183);
    assert(!pc_input());
    frame+=7;
    cursor(1024,88,60,78);
    pc_click(430,360,1);
    assert(pc_input()==64);
    pc_cancel();
    assert(!pc_input());
    frame+=7;
    cursor(512,184,21,192);
    pc_click(490,200,1);
    assert(pc_input()==32);
    frame+=44;
    assert(!pc_input());
    frame+=7;
    cursor(512,32,38,194);
    jail_pc_sprite(frame,390,18,745,522,0xffffffff,.4f);
    pc_click(790,532,1);
    assert(pc_input()==8);
    pc_cancel();
    pc_click(420,420,2);
    assert(pc_input()==0x4000);
    puts("JAIL mouse input OK");
}
