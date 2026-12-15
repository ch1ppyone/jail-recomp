#pragma once
enum PcScene { NONE_PC, STORY_PC, LOG_PC, TITLE_PC, ALBUM_PC, LIST_PC, PICTURE_PC, MOVIE_PC, CONFIG_PC, SAVE_PC, SKILL_PC, CARD_PC, QUESTION_PC };
typedef struct { uint64_t frame; int scene,row,tab; int knob[10],music; int hints[15]; } PcView;
static PcView pc_view;
static struct { int scene,row,tab,slider,action,prior; uint64_t expires,release,next; unsigned mask; } pc;
static const unsigned pc_bits[]={0x2000,0x4000,0x1000,0x8000,256,512,8,1,256,512,0,16,32,64,128};
void jail_pc_sprite(uint64_t f,int w,int h,int x,int y,unsigned colour,float u){
    int scene=0,row=-1,tab=-1,slider=-1,hint=-1;
    if(w==1024 && h==128 && x==0 && y==427) scene=STORY_PC;
    if(w==825 && h==16 && x==68) scene=LOG_PC;
    if(w==122 && h==31 && x>550 && y>=305 && y<500 && (colour>>24)>192)
        scene=TITLE_PC,row=(y-305)/50;
    if(w==128 && h==32 && y==290 && (colour&0xffffff)==255)
        scene=ALBUM_PC,row=(x-190)/150;
    if(w==1024 && h==72 && x==61 && y>=70 && y<470) scene=LIST_PC,row=(y-70)/57;
    if(w==1024 && h==88 && x==60 && y>=70 && y<475) scene=PICTURE_PC,row=(y-70)/81;
    if(w==512 && h==184 && y==192 && x>=20 && x<920) scene=MOVIE_PC,row=(x-20)/310;
    if(w==126 && h==20 && y==76) scene=CONFIG_PC,tab=(x-320)/140;
    if(w==1024 && h==64 && x==230 && y>=140 && y<510) scene=CONFIG_PC,row=(y-140)/40;
    if(w==21 && h==20 && y>=140 && y<510) slider=(y-140)/40;
    if(w==10 && h==89 && y>=70 && y<470) scene=SAVE_PC,row=(y-70)/80;
    if(w==512 && h==32 && x==38 && y>=190 && y<480) scene=SKILL_PC,row=(y-190)/30;
    if(w==512 && h==512 && y>=385 && y<420 && x>=180 && x<830) scene=CARD_PC,row=(x-180)/90;
    if(w==72 && h==32 && y>=290 && y<330 && (colour>>24)>192 && x>300 && x<600) scene=QUESTION_PC,row=x>=480;
    if(w==390 && h==18 && y>=510 && u>=0 && u<1) hint=(int)(u*15+.5f);
    int music=w==26 && h==29 && y==468;
    if(!scene && slider<0 && hint<0 && !music)return;
    pthread_mutex_lock(&pc_lock);
    if(pc_view.frame!=f)pc_view=(PcView){.frame=f,.row=-1,.tab=-1};
    if(scene && scene>=pc_view.scene){
        pc_view.scene=scene;
        if(row>=0)pc_view.row=row;
        if(tab>=0)pc_view.tab=tab;
    }
    if(music)pc_view.music=1;
    if(slider>=0)pc_view.knob[slider]=x+10;
    if(hint>=0 && hint<15)pc_view.hints[hint]=x;
    pthread_mutex_unlock(&pc_lock);
}
static void pc_cancel(void){
    pthread_mutex_lock(&pc_lock);
    memset(&pc,0,sizeof pc);
    pthread_mutex_unlock(&pc_lock);
}
static void pc_click(int x,int y,int button){
    uint64_t f=display_frames();
    pthread_mutex_lock(&pc_lock);
    PcView v=pc_view;
    if(v.frame+6<f)v=(PcView){0};
    int row=-1,tab=-1,slider=0,action=0;
    int side=v.scene==CARD_PC||v.scene==ALBUM_PC||v.scene==MOVIE_PC||v.scene==QUESTION_PC;
    if(button==5){
        if(v.scene==STORY_PC)action=0x1000;
        else if(v.scene==LOG_PC){
            for(int i=0;i<4;i++)if(v.hints[i]==678)action=pc_bits[i];
        }
    }
    else if(button==3 && v.scene==STORY_PC)action=0x1000;
    else if(button==2)action=0x4000;
    else if(button>=3)action=button==3?(side?128:16):(side?32:64);
    else if(y>=510 && v.scene!=QUESTION_PC){
        int near=100;
        for(int i=0;i<15;i++)if(v.hints[i] && x>=v.hints[i] && x-v.hints[i]<near){
            near=x-v.hints[i];action=pc_bits[i];
        }
    } else switch(v.scene){
        case TITLE_PC:
            if(x>500 && y>=302 && y<502)row=(y-302)/50,action=0x2000;
            break;
        case ALBUM_PC:
            if(x>=185 && x<785 && y>=185 && y<340)row=(x-185)/150,action=0x2000;
            break;
        case LIST_PC:
        case PICTURE_PC: {
            int pitch=v.scene==PICTURE_PC?81:57;
            int count=v.scene==PICTURE_PC?5:v.music?6:7;
            if(x>=900)action=y<270?16:64;
            else if(x>=55 && y>=80 && y<80+pitch*count){
                row=(y-80)/pitch;
                if(v.hints[0])action=0x2000;
            }else if(v.music && y>440 && x>=415 && x<=610)action=x<480?128:x>555?32:0x2000;
            break;
        }
        case MOVIE_PC:
            if(x>=15 && x<945 && y>=180 && y<385)row=(x-15)/310,action=0x2000;
            break;
        case CONFIG_PC:
            if(y>=65 && y<110 && x>=310 && x<870)tab=(x-310)/140;
            else if(x>=210 && x<920 && y>=136 && y<505){
                row=(y-136)/40;
                if(v.knob[row])slider=x<600?600:x>815?815:x;
                else if(x>=550)action=x<710?128:32;
            }
            break;
        case SAVE_PC:
            if(x>=30 && x<=930 && y>=72 && y<472)row=(y-72)/80,action=0x2000;
            break;
        case SKILL_PC:
            if(x>=35 && x<=450 && y>=194 && y<284)row=(y-194)/30,action=0x2000;
            else if(y>=95 && y<140)action=x<145?256:512;
            else if(x>=480 && y>=190)action=32;
            break;
        case CARD_PC:
            if(y>=400 && y<501 && x>=195 && x<825)row=(x-195)/90,action=0x2000;
            break;
        case QUESTION_PC:
            if(x>=370 && x<=595 && y>=280 && y<350)row=x>=480,action=0x2000;
            break;
        default: action=0x2000;
    }
    if(row<0 && tab<0 && !action){pthread_mutex_unlock(&pc_lock);return;}
    pc.scene=v.scene;pc.row=row;pc.tab=tab;pc.slider=slider;pc.action=action;pc.prior=0;pc.expires=f+(v.scene==TITLE_PC?120:84);
    pthread_mutex_unlock(&pc_lock);
}
/* Wait for the game's highlight to arrive before confirming. Never send
 * a pending confirmation into the next menu or across an expired frame. */
static unsigned pc_input(void){
    uint64_t f=display_frames();
    static const char *script=(void*)-1;
    if(script==(void*)-1)script=getenv("JAIL_PC_CLICKS");
    while(script && *script){
        unsigned at;int x,y,b,n;
        if(sscanf(script,"%u:%d:%d:%d%n",&at,&x,&y,&b,&n)!=4 || at>f)break;
        pc_click(x,y,b);script+=n;if(*script==',')script++;
    }
    pthread_mutex_lock(&pc_lock);
    if(f>=pc.release)pc.mask=0;
    if(pc.expires && f>=pc.next){
        PcView v=pc_view;
        unsigned bit=0;
        if(f>pc.expires || (pc.scene && (pc.scene!=v.scene || f>v.frame+30)))pc.expires=0;
        else if(pc.scene && f>v.frame+2){ /* highlight fading between menu entries */ }
        else if(pc.tab>=0 && v.tab!=pc.tab){if(v.tab>=0)bit=pc.tab>v.tab?512:256;}
        else if(pc.row>=0 && v.row!=pc.row){
            int side=v.scene==CARD_PC||v.scene==ALBUM_PC||v.scene==MOVIE_PC||v.scene==QUESTION_PC;
            if(v.row>=0){
                int forward=pc.row>v.row;
                if(v.scene==TITLE_PC && abs(pc.row-v.row)==3)forward=!forward;
                bit=forward?(side?32:64):(side?128:16);
            }
        }else if(pc.slider && pc.row>=0 && v.knob[pc.row]){
            int diff=pc.slider-v.knob[pc.row];
            if(pc.prior && (diff*pc.prior<=0 || diff==pc.prior)){
                if(abs(pc.prior)<abs(diff))bit=diff>0?32:128;
                pc.expires=0;
            }else if(abs(diff)>10){bit=diff>0?32:128;pc.prior=diff;}
            else pc.expires=0;
        }else {bit=pc.action;pc.expires=0;}
        if(bit){pc.mask=bit;pc.release=f+3;pc.next=f+(pc.scene==TITLE_PC?21:7);}
    }
    unsigned result=pc.mask;
    pthread_mutex_unlock(&pc_lock);
    return result;
}
int jail_pc_selected_card(void){
    pthread_mutex_lock(&pc_lock);
    int visible=pc_view.scene==CARD_PC && display_frames()<=pc_view.frame+4;
    int slot=visible?pc_view.row:-1;
    pthread_mutex_unlock(&pc_lock);
    return slot;
}
