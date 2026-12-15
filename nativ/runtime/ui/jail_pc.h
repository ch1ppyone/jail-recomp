/* Included by window.c. SDL owns device selection. The GPU publishes the
 * visible cursor and the guest consumes clicks as short controller presses. */
#include "pad_family.h"
extern uint64_t display_frames(void);
static pthread_mutex_t pc_lock=PTHREAD_MUTEX_INITIALIZER;
static int pc_family, pc_version;
static int pc_cross_confirm=1;
/* Only physical bindings need translation. Mouse actions and scripted input
 * already use guest masks. Keep both buttons intact if held together. */
static uint32_t pc_guest_buttons(uint32_t bits) {
    if (!__atomic_load_n(&pc_cross_confirm,__ATOMIC_ACQUIRE)) return bits;
    return (bits & ~(CIRCLE|CROSS)) | ((bits & CROSS)?CIRCLE:0) | ((bits & CIRCLE)?CROSS:0);
}
static wchar_t pc_names[8][12]={L"C",L"X",L"V",L"Z",L"Q",L"E",L"ENT",L"RSh"};
int jail_pc_family(void){
    pthread_mutex_lock(&pc_lock);
    int family=pc_family;
    pthread_mutex_unlock(&pc_lock);
    return family;
}
static int pc_keys[8]={ 'C','X','V','Z','Q','E',13,9 };
static int pc_phys[8]={1,0,3,2,9,10,6,4};
static void pc_device(int type) {
    if (!jail_display()) return;
    int family=type<0?0:pad_family(type,0)==PAD_FAM_PS?1:2;
#ifdef __ANDROID__
    /* The on-screen buttons carry PlayStation symbols. */
    if (type<0 && window_osb_shown()) family=1;
#endif
    int prompts=settings_int("jail_prompts",0);
    if(prompts>=1 && prompts<=3) family=prompts-1;
    int cross=settings_int("jail_cross_confirm",1)!=0;
    const int kb[]={KB_CIRCLE,KB_CROSS,KB_TRIANGLE,KB_SQUARE,KB_L,KB_R,KB_START,KB_SELECT};
    const int pb[]={PADB_CIRCLE,PADB_CROSS,PADB_TRIANGLE,PADB_SQUARE,PADB_L,PADB_R,PADB_START,PADB_SELECT};
    pthread_mutex_lock(&pc_lock);
    int change=pc_family!=family || __atomic_load_n(&pc_cross_confirm,__ATOMIC_RELAXED)!=cross;
    __atomic_store_n(&pc_cross_confirm,cross,__ATOMIC_RELEASE);
    pc_family=family;
    for(int i=0;i<8;i++){
        int key=kb_binds[kb[i]].kc, btn=pad_map[pb[i]];
        if(key!=pc_keys[i] || btn!=pc_phys[i]) change=1;
        pc_keys[i]=key; pc_phys[i]=btn;
        const char *name=SDL_GetKeyName(pc_keys[i]);
        if(!name || !*name) name="-";
        if(pc_keys[i]==SDLK_RETURN) name="ENT";
        if(pc_keys[i]==SDLK_RSHIFT) name="RSh";
        if(pc_keys[i]==SDLK_LSHIFT) name="LSh";
        if(pc_keys[i]==SDLK_SPACE) name="SPC";
        int j=0;
        while(*name && j<10) pc_names[i][j++]=SDL_StepUTF8(&name,NULL);
        pc_names[i][j]=0;

    }
    if(change) __atomic_add_fetch(&pc_version,1,__ATOMIC_RELEASE);
    pthread_mutex_unlock(&pc_lock);
}
int jail_pc_version(void){return __atomic_load_n(&pc_version,__ATOMIC_ACQUIRE);}
int jail_pc_icons(int *phys,wchar_t keys[8][12]){
    pthread_mutex_lock(&pc_lock);
    int family=pc_family;
    for(int i=0;i<8;i++){
        int source=(i<2 && __atomic_load_n(&pc_cross_confirm,__ATOMIC_RELAXED)) ? 1-i : i;
        phys[i]=pc_phys[source];
        memcpy(keys[i],pc_names[source],sizeof pc_names[source]);
    }
    pthread_mutex_unlock(&pc_lock);
    return family;
}
#include "jail_click.h"
static int pc_mouse(const SDL_Event *e){
    if(!settings_int("jail_clicks",1))return 0;
    if(e->type==SDL_EVENT_MOUSE_WHEEL){
        float delta=e->wheel.y;
        if(e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED)delta=-delta;
        if(delta)pc_click(0,0,delta>0?3:4);
        return 1;
    }
    if(e->type!=SDL_EVENT_MOUSE_BUTTON_DOWN || (e->button.button!=SDL_BUTTON_LEFT && e->button.button!=SDL_BUTTON_RIGHT))return 0;
    int w,h;SDL_GetWindowSize(win,&w,&h);
    if(w<=0||h<=0)return 1;
    float sx,sy,sw,sh,x,y,a,b;
    present_rect(w,h,960,544,&sx,&sy,&sw,&sh,&x,&y,&a,&b);
    if(e->button.x<x || e->button.x>=x+a || e->button.y<y || e->button.y>=y+b)return 1;
    jail_panel(&x,&y,&a,&b);
    pc_click((e->button.x-x)*960/a,(e->button.y-y)*544/b,e->button.button==SDL_BUTTON_LEFT?1:2);
    return 1;
}
