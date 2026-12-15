#pragma once
#include "jail_slots.h"
namespace jail_menu {
static SDL_GPUTexture *slot_images[SLOT_ROWS];
static void release_slots() {
    for(auto &image:slot_images) {
        if(image) SDL_ReleaseGPUTexture(manual_device,image);
        image=nullptr;
    }
}
static SDL_GPUTexture *slot_image(int row,const JailSlot &slot) {
    static uint16_t cache[SLOT_ROWS][SLOT_H][SLOT_W];
    auto &image=slot_images[row];
    static const uint16_t blank[SLOT_H][SLOT_W]={};
    if(!std::memcmp(blank,slot.photo,sizeof slot.photo)) return nullptr;
    if(image && !std::memcmp(cache[row],slot.photo,sizeof slot.photo)) return image;
    if(image) SDL_ReleaseGPUTexture(manual_device,image);
    std::memcpy(cache[row],slot.photo,sizeof slot.photo);
    unsigned char rgba[SLOT_H][SLOT_W][4];
    for(int y=0;y<SLOT_H;y++) for(int x=0;x<SLOT_W;x++) {
        unsigned p=slot.photo[y][x];
        auto &v=rgba[y][x];
        v[0]=(p>>11)*255/31;
        v[1]=((p>>5)&63)*255/63;
        v[2]=(p&31)*255/31;
        v[3]=255;
    }
    return image=upload_rgba(&rgba[0][0][0],SLOT_W,SLOT_H);
}
static bool slot_menu(float w,float h) {
    static JailSlots v;
    if(!active || w<=0 || h<=0 || !jail_slots_view(&v)) return false;
    float s=std::fmin(w/960.f,h/544.f);
    Canvas a{ImGui::GetBackgroundDrawList(),s,(h-544*s)/2,(w-960*s)/2};
    auto *d=a.d;
    const ImU32 bg=IM_COL32(9,10,15,255);
    d->AddRectFilledMultiColor({0,0},{w,h},IM_COL32(60,12,27,255),bg,bg,bg);
    a.iris(66,47);
    a.label(display,18,98,39,"J A I L",white);
    a.label(bold,11,98,57,"TOKYO GHOUL",muted);
    a.line(204,30,204,64,IM_COL32(255,255,255,50));
    a.label(bold,27,230,46,v.saving?tr("Сохранение","Save game","セーブ"):tr("Загрузка","Load game","ロード"),white);
    const auto &current=v.rows[v.selected];
    char text[96];
    std::snprintf(text,sizeof text,tr("СЛОТ  %02d","SLOT  %02d","スロット  %02d"),current.number);
    a.label(bold,15,853,46,text,white,1);
    for(int i=0;i<2;i++) {
        float y=i?56:33,dir=i?1:-1;
        bool hover=ImGui::IsMouseHoveringRect(a.at(870,y-11),a.at(916,y+11),false);
        if(hover) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if(ImGui::IsMouseClicked(0)) jail_slots_click(v.serial,v.selected,i?64:16);
        }
        for(int side:{-1,1}) a.line(893+side*6,y-dir*2,893,y+dir*3,hover?red:white,2);
    }
    for(int i=0;i<SLOT_ROWS;i++) {
        const JailSlot &r=v.rows[i];
        float y=86+77*i;
        bool on=i==v.selected;
        ImVec2 p=a.at(44,y),q=a.at(916,y+69);
        bool hover=ImGui::IsMouseHoveringRect(p,q,false);
        d->AddRectFilled(p,q,on?IM_COL32(65,20,36,255):IM_COL32(24,25,34,255),6*s);
        d->AddRect(p,q,hover?white:on?red:IM_COL32(255,255,255,23),6*s,0,(on?1.7f:1)*s);
        if(on) a.line(46,y+10,46,y+59,red,4);
        std::snprintf(text,sizeof text,"%02d",r.number);
        a.label(bold,24,85,y+34,text,on?white:muted,.5f);
        auto u=a.at(127,y+7),b=a.at(228,y+62);
        d->AddRectFilled(u,b,ink,3*s);
        if(r.occupied) {
            if(auto *image=slot_image(i,r)) d->AddImage((ImTextureID)(intptr_t)image,u,b);
            else a.iris(177.5f,y+34);
            d->PushClipRect(a.at(248,y),a.at(697,y+68),true);
            a.label(bold,19,250,y+22,r.name[0]?r.name:tr("Сохранение","Save data","セーブデータ"),white);
            d->PopClipRect();
            std::snprintf(text,sizeof text,"%s    %s",r.date,r.time);
            a.label(body,15,250,y+47,text,muted);
            a.label(bold,12,806,y+21,tr("ВРЕМЯ В ИГРЕ","PLAY TIME","プレイ時間"),muted,1);
            a.label(bold,18,806,y+45,r.play,white,1);
            if(r.locked) {
                d->AddCircle(a.at(838,y+31),6*s,muted,20,2*s);
                d->AddRectFilled(a.at(829,y+31),a.at(847,y+44),muted,2*s);
            }
        } else {
            a.line(168,y+34,187,y+34,muted);
            if(v.saving) a.line(177.5f,y+25,177.5f,y+43,muted);
            a.label(body,18,250,y+34,tr("Свободный слот","Empty slot","空きスロット"),on?white:muted);
        }
        if(on) a.arrow(882,y+34,1,white);
        if(hover) {
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if(ImGui::IsMouseClicked(0)) jail_slots_click(v.serial,i,0x2000);
        }
    }
    if(dialog_button(a,44,478,130,tr("Назад","Back","戻る"),false))
        jail_slots_click(v.serial,v.selected,0x4000);
    if(v.saving && current.occupied) {
        if(!current.locked && dialog_button(a,250,478,132,tr("Удалить","Delete","削除"),false))
            jail_slots_click(v.serial,v.selected,0x1000);
        if(dialog_button(a,current.locked?668:394,478,246,current.locked?tr("Снять защиту","Unlock","ロック解除"):tr("Защитить","Lock","ロック"),current.locked))
            jail_slots_click(v.serial,v.selected,0x8000);
    }
    if(v.saving ? !current.locked : current.occupied) {
        const char *action=v.saving?tr("Сохранить","Save","セーブ"):tr("Загрузить","Load","ロード");
        if(dialog_button(a,668,478,248,action,true)) jail_slots_click(v.serial,v.selected,0x2000);
    }
    return true;
}
}
