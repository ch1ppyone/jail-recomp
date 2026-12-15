static SDL_GPUTexture *upload_rgba(const unsigned char *rgba,int w,int h) {
    if(!manual_cmd || !manual_device)return nullptr;
    SDL_GPUTexture *texture=nullptr;
    SDL_GPUTransferBufferCreateInfo info={};
    info.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size=w*h*4;
    auto *buf=SDL_CreateGPUTransferBuffer(manual_device,&info);
    void *dest=buf?SDL_MapGPUTransferBuffer(manual_device,buf,false):nullptr;
    if(dest){
        std::memcpy(dest,rgba,info.size);
        SDL_UnmapGPUTransferBuffer(manual_device,buf);
        SDL_GPUTextureCreateInfo ti={};
        ti.type=SDL_GPU_TEXTURETYPE_2D;
        ti.format=SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ti.usage=SDL_GPU_TEXTUREUSAGE_SAMPLER;
        ti.width=w;ti.height=h;ti.layer_count_or_depth=1;ti.num_levels=1;
        ti.sample_count=SDL_GPU_SAMPLECOUNT_1;
        texture=SDL_CreateGPUTexture(manual_device,&ti);
        if(texture){
            auto *pass=SDL_BeginGPUCopyPass(manual_cmd);
            if(pass){
                SDL_GPUTextureTransferInfo from={};
                from.transfer_buffer=buf;from.pixels_per_row=w;from.rows_per_layer=h;
                SDL_GPUTextureRegion to={};
                to.texture=texture;to.w=w;to.h=h;to.d=1;
                SDL_UploadToGPUTexture(pass,&from,&to,false);
                SDL_EndGPUCopyPass(pass);
            }else{
                SDL_ReleaseGPUTexture(manual_device,texture);
                texture=nullptr;
            }
        }
    }
    if(buf)SDL_ReleaseGPUTransferBuffer(manual_device,buf);
    return texture;
}

/* Included inside jail_menu. Hyperlinks are in the manual's 960x544 coordinates.
 * Decode only when switching sheets. Record the upload in the UI command buffer
 * before ImGui's render pass, including the forced headless capture path. */
namespace manual {
struct Link { int x,y,r,b,to; };
static std::vector<Link> links;
static const char *const editions[]={"RU","EN","JP"};
static int lang=-1, sheet=1, cached=-1, entry;
static bool open;
static float zoom=1, panX,panY;
static SDL_GPUTexture *texture;

static void release() {
    if(texture) SDL_ReleaseGPUTexture(manual_device,texture);
    texture=nullptr;
    cached=-1;
    links.clear();
}
static void close() {
    open=false;
    release();
}
static void show() {
    if(lang<0)lang=static_cast<int>(menu_language);
    open=true;
}
static void go(int n) {
    sheet=clamp(n,1,22);
    entry=0;
    panX=panY=0;
}
static void upload() {
    if(!manual_cmd || cached==lang*100+sheet)return;
    release();
    cached=lang*100+sheet;
    const char *base=std::getenv("JAIL_MANUAL");
    std::string prefix=std::string(base && *base?base:"assets/jail/manual")+"/"+editions[lang];
    char suffix[24];
    std::snprintf(suffix,sizeof suffix,"-%02d.png",sheet);
    size_t bytes=0;
    auto *data=(unsigned char*)SDL_LoadFile((prefix+suffix).c_str(),&bytes);
    if(!data)return;
    int w,h,channels;
    auto *rgba=bytes<=16777216 && stbi_info_from_memory(data,(int)bytes,&w,&h,&channels)
               && w>0 && w<=3840 && h>0 && h<=2176
        ?stbi_load_from_memory(data,(int)bytes,&w,&h,&channels,4):nullptr;
    SDL_free(data);
    if(!rgba)return;
    texture=upload_rgba(rgba,w,h);
    stbi_image_free(rgba);
    if(!texture)return;
    auto *map=(char*)SDL_LoadFile((prefix+".links").c_str(),nullptr);
    if(!map)return;
    for(char *row=map;row && *row;){
        Link l;
        int n;
        if(std::sscanf(row,"%d %d %d %d %d %d",&n,&l.x,&l.y,&l.r,&l.b,&l.to)==6
            && n==sheet && l.to>=1 && l.to<=22)links.push_back(l);
        row=std::strchr(row,'\n');
        if(row)row++;
    }
    SDL_free(map);
}
static void draw(ImGuiIO &io) {
    float w=io.DisplaySize.x,h=io.DisplaySize.y,s=std::fmin(w/960.f,h/544.f);
    auto *d=ImGui::GetBackgroundDrawList();
    Canvas a{d,s,0,(w-960*s)/2};
    const float foot=h/s-22;
    const bool click=ImGui::IsMouseClicked(0);
    auto key=[](ImGuiKey k){return ImGui::IsKeyPressed(k,false);};
    auto button=[&](float x,float y,float width,const char *label,bool on=false){
        auto lo=a.at(x-width/2,y-14),hi=a.at(x+width/2,y+14);
        bool over=ImGui::IsMouseHoveringRect(lo,hi,false);
        if(over)ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        d->AddRectFilled(lo,hi,on?red:over?IM_COL32(91,38,53,255):IM_COL32(43,45,55,255),3*s);
        a.label(bold,14,x,y,label,white,.5f);
        return click && over;
    };
    d->AddRectFilled({0,0},{w,h},IM_COL32(9,10,14,255));
    if(button(68,22,105,tr("<  Меню","<  Menu","<  メニュー")) || key(ImGuiKey_Backspace) ||
       key(ImGuiKey_GamepadFaceRight) || key(ImGuiKey_M)){close();return;}
    a.label(bold,16,143,22,tr("РУКОВОДСТВО","MANUAL","ゲーム説明書"),white);
    if(button(460,22,152,tr("Содержание","Contents","目次")) || key(ImGuiKey_C) || key(ImGuiKey_GamepadFaceLeft))go(2);
    if(key(ImGuiKey_L) || key(ImGuiKey_GamepadFaceUp))lang=(lang+1)%3;
    for(int i=0;i<3;i++)if(button(659+55*i,22,50,editions[i],lang==i))lang=i;
    int delta=0;
    if(button(823,22,32,"+")||key(ImGuiKey_Equal)||key(ImGuiKey_KeypadAdd)||key(ImGuiKey_GamepadR2))delta=1;
    if(button(928,22,32,"−")||key(ImGuiKey_Minus)||key(ImGuiKey_KeypadSubtract)||key(ImGuiKey_GamepadL2))delta=-1;
    char pct[18];
    std::snprintf(pct,sizeof pct,"%d%%",(int)(zoom*100));
    bool fit=button(875,22,60,pct)||key(ImGuiKey_0);
    if(io.MouseWheel)delta=io.MouseWheel>0?1:-1;
    float old=zoom;
    zoom=fit?1.f:std::fmax(1.f,std::fmin(4.f,zoom+.25f*delta));
    panX*=zoom/old;panY*=zoom/old;
    if(button(40,foot,48,"<")||key(ImGuiKey_PageUp)||key(ImGuiKey_LeftArrow)||
       key(ImGuiKey_GamepadDpadLeft)||key(ImGuiKey_GamepadL1))go(sheet-1);
    if(button(920,foot,48,">")||key(ImGuiKey_PageDown)||key(ImGuiKey_RightArrow)||
       key(ImGuiKey_GamepadDpadRight)||key(ImGuiKey_GamepadR1))go(sheet+1);
    if(key(ImGuiKey_Home))go(1);
    if(key(ImGuiKey_End))go(22);
    char count[16];
    std::snprintf(count,sizeof count,"%02d / 22",sheet);
    a.label(bold,15,110,foot,count,white,.5f);
    a.label(body,13,170,foot,jail_pc_family()?
        tr("Бамперы   Листать      Верхняя кнопка   Язык      Триггеры   Масштаб","Bumpers   Pages      Top button   Language      Triggers   Zoom","L1・R1 / LB・RB   ページ送り      △ / Y   言語      トリガー   拡大・縮小"):
        tr("←  →   Страницы      L   Язык      Колесо   Масштаб      M   Назад","←  →   Pages      L   Language      Wheel   Zoom      M   Back","←  →   ページ送り      L   言語      ホイール   拡大・縮小      M   戻る"),muted);
    for(int i=0;i<22;i++){
        float x=693+i*8.6f;
        d->AddRectFilled(a.at(x,foot-4),a.at(x+6,foot+4),i==sheet-1?red:IM_COL32(80,82,92,255));
        if(ImGui::IsMouseHoveringRect(a.at(x,foot-12),a.at(x+8.6f,foot+12),false)){
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if(click)go(i+1);
        }
    }
    upload();
    if(!texture){
        a.label(body,18,480,h/s/2,tr("Страница недоступна","Page unavailable","ページを表示できません"),white,.5f);
        return;
    }
    float avail=h-88*s;
    float k=std::fmin(w/960,avail/544)*zoom;
    float dx=std::fmax(0.f,(960*k-w)/2),dy=std::fmax(0.f,(544*k-avail)/2);
    bool inside=ImGui::IsMouseHoveringRect({0,44*s},{w,h-44*s},false);
    if(inside && ImGui::IsMouseDragging(0)){
        panX+=io.MouseDelta.x;panY+=io.MouseDelta.y;
    }
    float speed=io.DeltaTime*500*s;
    panX+=speed*(ImGui::IsKeyDown(ImGuiKey_GamepadLStickLeft)-ImGui::IsKeyDown(ImGuiKey_GamepadLStickRight));
    panY+=speed*(ImGui::IsKeyDown(ImGuiKey_GamepadLStickUp)-ImGui::IsKeyDown(ImGuiKey_GamepadLStickDown));
    panX=std::fmin(dx,std::fmax(-dx,panX));
    panY=std::fmin(dy,std::fmax(-dy,panY));
    Canvas paper{d,k,(h-544*k)/2+panY,(w-960*k)/2+panX};
    d->PushClipRect({0,44*s},{w,h-44*s},true);
    d->AddImage((ImTextureID)(intptr_t)texture,paper.at(0,0),paper.at(960,544));
    int jump=0;
    if(!links.empty()){
        int move=(key(ImGuiKey_DownArrow)||key(ImGuiKey_GamepadDpadDown))-
                 (key(ImGuiKey_UpArrow)||key(ImGuiKey_GamepadDpadUp));
        int size=(int)links.size();
        entry=(entry+move+size)%size;
        for(int i=0;i<size;i++){
            const auto &l=links[i];
            ImVec2 lo=paper.at(l.x,l.y),hi=paper.at(l.r,l.b);
            bool over=inside && ImGui::IsMouseHoveringRect(lo,hi,false);
            if(over){
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                if(ImGui::IsMouseReleased(0) && !ImGui::IsMouseDragPastThreshold(0)
                   && ImGui::IsMousePosValid(&io.MouseClickedPos[0]) &&
                   ImRect(lo,hi).Contains(io.MouseClickedPos[0]))jump=l.to;
            }
            if(over || (sheet==2 && entry==i))d->AddRect(lo,hi,red,0,2*s);
        }
        if(key(ImGuiKey_Enter)||key(ImGuiKey_GamepadFaceDown))jump=links[entry].to;
    }
    d->PopClipRect();
    if(jump)go(jump);
}
}
