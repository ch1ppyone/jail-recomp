#pragma once
#include "jail_dialog.h"
namespace jail_menu {
static const char *dialog_topic(JailDialogTopic topic) {
    switch (topic) {
    case JD_OPTIONS: return tr("НАСТРОЙКИ","SETTINGS","設定");
    case JD_FIGHT: return tr("БОЙ","BATTLE","バトル");
    case JD_STORY: return tr("СЮЖЕТ","STORY","ストーリー");
    default: return tr("СИСТЕМА","SYSTEM","システム");
    }
}
static Canvas dialog_panel(float w,float h,JailDialogTopic topic,float extra=0) {
    const float s=std::fmin(w/960.f,h/544.f);
    Canvas a{ImGui::GetBackgroundDrawList(),s,(h-(544+extra)*s)/2,(w-960*s)/2};
    const ImU32 bg=IM_COL32(9,10,15,255), glow=IM_COL32(60,12,27,255);
    a.d->AddRectFilledMultiColor({0,0},{w,h},glow,bg,bg,bg);
    a.d->AddRectFilled(a.at(194,145),a.at(766,399+extra),IM_COL32(20,21,29,255),9*s);
    a.d->AddRect(a.at(194,145),a.at(766,399+extra),IM_COL32(255,255,255,30),9*s);
    a.line(222,146,304,146,red,3);
    a.iris(245,193);
    a.label(display,18,282,185,"J A I L",white);
    a.label(bold,11,282,203,"TOKYO GHOUL",muted);
    a.label(bold,12,733,194,dialog_topic(topic),muted,1);
    a.line(226,230,734,230,IM_COL32(255,255,255,23),1);
    return a;
}
static bool dialog_button(const Canvas &a,float x,float y,float width,const char *label,bool selected) {
    const ImVec2 p=a.at(x,y),q=a.at(x+width,y+43);
    bool hover=ImGui::IsMouseHoveringRect(p,q,false);
    a.d->AddRectFilled(p,q,selected?IM_COL32(211,18,54,255):IM_COL32(39,41,53,255),5*a.scale);
    if (hover) {
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        a.d->AddRect(p,q,white,5*a.scale);
    }
    a.label(bold,16,x+width/2,y+21,label,white,.5f);
    return hover && ImGui::IsMouseClicked(0);
}

static bool system_dialog(float w,float h) {
    JailDialog v;
    if (!active || w<=0 || h<=0 || !jail_dialog_view(&v)) return false;
    const auto &m=*v.message;
    const char *message=tr(m.ru,m.en,m.jp);
    const float scale=std::fmin(w/960.f,h/544.f);
    const float width=scale*508;
    const char *split=std::strchr(message,'\n');
    const char *detail=split?split+1:nullptr;
    float px=std::fmax(1.f,std::round(24*scale)), secondary, titleHeight, height;
    do {
        secondary=std::fmax(1.f,std::round(px*.75f));
        titleHeight=bold->CalcTextSizeA(px,FLT_MAX,width,message,split).y;
        height=titleHeight;
        if (detail) height+=11*scale+body->CalcTextSizeA(secondary,FLT_MAX,width,detail).y;
        if (height<=220*scale || px<=14*scale || px<=1) break;
        --px;
    } while (true);
    const float extra=std::fmax(0.f,height/scale-68);
    Canvas a=dialog_panel(w,h,m.topic,extra);
    a.d->AddText(bold,px,a.at(226,251),white,message,split,width);
    if (detail) a.d->AddText(body,secondary,a.at(226,262+titleHeight/scale),muted,detail,nullptr,width);
    if (!v.count) {
        float x=226+413*(.5f+.5f*std::sin((float)ImGui::GetTime()*3));
        a.line(226,356+extra,734,356+extra,IM_COL32(51,53,69,255),3);
        a.line(x,356+extra,x+95,356+extra,red,3);
        return true;
    }
    const char *labels[]={tr("Да","Yes","はい"),tr("Нет","No","いいえ"),tr("Назад","Back","戻る")};
    const float bw=v.count==1?188:152;
    for (int i=0;i<v.count;++i) {
        const float x=734-bw-(v.count-1-i)*(bw+12);
        const char *label=v.question?labels[i]:tr("Продолжить","Continue","続ける");
        if (dialog_button(a,x,334+extra,bw,label,i==v.selected)) jail_dialog_click(v.serial,i);
    }
    return true;
}
}
