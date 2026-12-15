#pragma once
/* Decorative margins only. These draw-list primitives create no input regions. */
namespace jail_menu {
static SDL_GPUTexture *portrait;
static bool tried_portrait;
static void release_frame_art() {
    if (portrait) SDL_ReleaseGPUTexture(manual_device,portrait);
    portrait=nullptr;
    tried_portrait=false;
}
static SDL_GPUTexture *frame_portrait() {
    if (tried_portrait || !manual_cmd) return portrait;
    tried_portrait=true;
    const char *manual_path=std::getenv("JAIL_MANUAL");
    std::string dir=manual_path ? manual_path : "assets/jail/manual";
    auto slash=dir.find_last_of("/\\");
    std::string file=dir.substr(0,slash)+"/kaneki-source.png";
    SDL_Surface *png=SDL_LoadPNG(file.c_str());
    if (!png) return nullptr;
    SDL_Surface *rgba=SDL_ConvertSurface(png,SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(png);
    if (rgba) {
        if (rgba->w==rgba->h && rgba->pitch==4*rgba->w)
            portrait=upload_rgba((const unsigned char *)rgba->pixels,rgba->w,rgba->h);
        SDL_DestroySurface(rgba);
    }
    return portrait;
}

/* A curved, tapering blade with an edge highlight. The clip rect keeps even
 * very narrow margins independent of the scene and the pointer transform. */
static void kagune(ImDrawList *d,ImVec2 a,ImVec2 b,ImVec2 c,float radius,ImU32 fill) {
    const ImDrawListFlags flags=d->Flags;
    // Adjacent segments share edges. Antialias only the outer contour.
    d->Flags &= ~ImDrawListFlags_AntiAliasedFill;
    ImVec2 last[3];
    for (int i=0;i<=36;i++) {
        float t=i/36.f,u=1-t;
        ImVec2 p{u*u*a.x+2*t*u*b.x+t*t*c.x,u*u*a.y+2*t*u*b.y+t*t*c.y};
        float dx=u*(b.x-a.x)+t*(c.x-b.x),dy=u*(b.y-a.y)+t*(c.y-b.y);
        float k=radius*u/std::fmax(1.f,std::sqrt(dx*dx+dy*dy));
        ImVec2 edge[3]={{p.x-dy*k,p.y+dx*k},p,{p.x+dy*k,p.y-dx*k}};
        if (i) {
            d->AddQuadFilled(last[0],last[1],edge[1],edge[0],fill);
            d->AddQuadFilled(last[1],last[2],edge[2],edge[1],IM_COL32(69,5,24,255));
            d->AddLine(last[0],edge[0],IM_COL32(237,46,74,210),std::fmax(1.f,radius*.035f));
        }
        for(int j=0;j<3;j++)last[j]=edge[j];
    }
    d->Flags=flags;
}
static void frame_art(float w,float h) {
    if (w<=0 || h<=0) return;
    float ratio=(960.f/544)*window_aspect_widen();
    float xpad=(w-h*ratio)*.5f,ypad=(h-w/ratio)*.5f;
    if (xpad<1 && ypad<1) return;
    auto *d=ImGui::GetBackgroundDrawList();
    const ImU32 dark=IM_COL32(12,12,22,255),wine=IM_COL32(62,8,27,255);
    if(ypad>=1) {
        for(int i=0;i<2;i++) {
            float y=i?h-ypad:0;
            d->PushClipRect({0,y},{w,y+ypad},true);
            d->AddRectFilledMultiColor({0,y},{w,y+ypad},wine,dark,wine,dark);
            for(int j=0;j<3;j++)
                kagune(d,{i?w:0,y+ypad*(j*.65f)},{w*.45f,y-ypad*(1+j*.35f)},
                       {i?w*.12f:w*.88f,y+ypad*1.35f},ypad*.34f,IM_COL32(147,14,42,255));
            d->PopClipRect();
        }
        return;
    }
    float s=h/544.f;
    for(int side=0;side<2;side++) {
        float x=side?w-xpad:0,mid=x+xpad*.5f;
        d->PushClipRect({x,0},{x+xpad,h},true);
        d->AddRectFilledMultiColor({x,0},{x+xpad,h},dark,wine,dark,IM_COL32(28,20,42,255));
        auto at=[&](float u,float v){return ImVec2{x+u*xpad,h*v};};
        kagune(d,at(1.3f,-.2f),at(-.5f,.08f),at(.16f,.66f),h*.105f,IM_COL32(126,9,36,255));
        kagune(d,at(-.6f,.2f),at(1.35f,-.1f),at(.8f,.42f),h*.042f,IM_COL32(185,15,49,255));
        if(!side && xpad>=100*s) {
            if(auto *tex=frame_portrait()) {
                float size=std::fmax(xpad*1.08f,h*.69f);
                float focus=std::fmin(.605f,.5f+std::fmax(0.f,.67f-xpad/h)*.3f);
                ImVec2 p{mid-size*focus,h*.49f-size*.46f};
                d->AddImage((ImTextureID)(intptr_t)tex,p,{p.x+size,p.y+size},{0,0},{1,1},IM_COL32(196,185,210,255));
                d->AddRectFilledMultiColor(at(0,.60f),at(1,.83f),0,0,dark,dark);
                d->AddRectFilled(at(0,.83f),at(1,1),dark);
            }
        }
        kagune(d,at(-.35f,1.15f),at(.2f,.64f),at(1.25f,.61f),h*.085f,IM_COL32(169,13,43,255));
        kagune(d,at(1.1f,1.12f),at(1.15f,.64f),at(.12f,.77f),h*.076f,IM_COL32(117,9,32,255));
        kagune(d,at(1.5f,.7f),at(.3f,.93f),at(-.15f,.7f),h*.044f,IM_COL32(213,20,53,255));
        if(side && xpad>=100*s) {
            float scale=std::fmin(xpad/162.f,s*1.55f);
            Canvas a{d,scale,h*.464f,mid};
            a.iris(0,-37);
            a.label(display,29,0,11,"J A I L",white,.5f);
            a.label(bold,11,0,37,"TOKYO GHOUL",muted,.5f);
        }
        float edge=side?x:x+xpad;
        d->AddRectFilled({edge-2*s,0},{edge+2*s,h},IM_COL32(120,12,36,255));
        d->PopClipRect();
    }
}
}
