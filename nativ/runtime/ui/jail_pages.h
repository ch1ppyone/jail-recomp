/* Included inside jail_menu, with the same canvas for keyboard, pad and pointer. */
struct Page { const char *id,*ru,*en,*jp; int icon,count,rows[8]; };
static const Page pages[]={
    {"Display","Экран","Display","画面",Resolution,7,{Resume,Resolution,Aspect,Rate,Fullscreen,HD,Classic}},
    {"Graphics","Графика","Graphics","グラフィック",Sharpness,8,{Samples,Antialias,Filtering,Sharpness,Saturation,Contrast,Hud,Fps}},
    {"Audio","Звук","Audio","音声",Volume,5,{Volume,BgmGain,VoiceGain,EffectsGain,Leveling}},
    {"Controls","Управление","Controls","操作",Hud,8,{Mode,Prompts,Confirm,Clicks,Shoulders,Rumble,PadTarget,PadApply}},
    {"Dialogue","Диалоги","Dialogue","会話",Size,3,{Size,Opacity,History,GameLanguage}},
};
constexpr int page_count=sizeof pages/sizeof *pages;
static void select_page(int i) {
    page=(i+page_count)%page_count;
    selected=0;
    focus=0;
}
static void reset() { select_page(0); }

static const char *name(int i) {
    static const char *ru[]={"Продолжить игру","Разрешение","Формат экрана","Положение HUD","Частота кадров","Сглаживание","Анизотропия","Резкость","Шрифт","Размер текста","Интервал","Общая громкость","Полный экран","Счётчик FPS","Профиль HD","Профиль Classic","Значки кнопок","Клики в игре","Кнопки L и R","Устройство ввода","Подтверждение","Музыка","Голоса","Эффекты","Выравнивание громкости","MSAA","Насыщенность","Контраст","Непрозрачность","Лимит знаков в секунду","Журнал и озвучка","Вибрация","Кнопка игры","Назначение","Язык игры"};
    static const char *en[]={"Resume","Resolution","Aspect ratio","HUD spread","Frame rate","Anti-aliasing","Anisotropy","Sharpness","Typeface","Text size","Letter spacing","Master volume","Fullscreen","FPS counter","HD preset","Classic preset","Button prompts","Game clicks","L and R buttons","Input device","Confirm button","Music","Voices","Effects","Volume leveling","MSAA","Saturation","Contrast" ,"Panel opacity","Characters per second","History and replay","Vibration","Game button","Binding","Game language"};
    static const char *jp[]={"ゲームに戻る","解像度","アスペクト比","HUDの位置","フレームレート","アンチエイリアス","異方性フィルタリング","シャープネス","フォント","文字サイズ","文字間隔","マスター音量","フルスクリーン","FPS表示","HD設定","クラシック設定","ボタン表示","クリック操作","L・Rボタン","入力機器","決定ボタン","音楽","ボイス","効果音","音量の均一化","MSAA","彩度","コントラスト" ,"背景の不透明度","毎秒の文字数","履歴と音声再生","振動","ゲームのボタン","割り当て","ゲーム言語"};
    static_assert(sizeof jp/sizeof *jp==Count && sizeof ru/sizeof *ru==Count && sizeof en/sizeof *en==Count);
    return tr(ru[i],en[i],jp[i]);
}
static const char *value_text(int row,char (&buf)[64]) {
    const int v=read_value(row);
    if (!enabled(row)) return tr("Недоступно","Unavailable","使用不可");
    switch(row) {
    case Resume: return "F10";
    case GameLanguage: return game_languages[v];
    case PadTarget: {
        static const char *keys[]={"Cross","Circle","Square","Triangle","Start","Select","Up","Down","Left","Right","L3","R3","L","R","L2","R2","PS"};
        return pad_target==PADB_N?tr("Сброс","Reset","リセット"):keys[pad_target];
    }
    case PadApply: {
        if(pad_target==PADB_N)return tr("Сбросить","Reset","初期化");
        if(g_pad_rebind>=0)return tr("Нажмите…","Press…","入力待ち");
        int b=jail_pad_button(pad_target);
        static const char *keys[]={"A","B","X","Y","View","Guide","Menu","LS","RS","LB","RB","Up","Down","Left","Right"};
        static const char *ps[]={"Cross","Circle","Square","Triangle","Share","PS","Options","L3","R3","L1","R1"};
        bool sony=jail_pad_sony();
        if(b==100)return sony?"L2":"LT";
        if(b==101)return sony?"R2":"RT";
        return b>=0 && b<15?(sony && b<11?ps[b]:keys[b]):"—";
    }
    case History: return "F3";
    case Reading: if(!v)return tr("Игра","Game","ゲーム"); std::snprintf(buf,sizeof buf,"%d",v);break;
    case HD: return "16:9    /    60 FPS";
    case Classic: return "Vita    /    30 FPS";
    case Mode: return v==2?tr("Клавиатура","Keyboard","キーボード"):v?tr("Геймпад","Gamepad","コントローラー"):tr("Авто","Auto","自動");
    case Prompts: return v==3?"Xbox":v==2?"PlayStation":v?tr("Клавиатура","Keyboard","キーボード"):tr("Авто","Auto","自動");
    case Confirm: return v?tr("Крест / A","Cross / A","× / A"):tr("Круг / B","Circle / B","○ / B");
    case Shoulders: return v?tr("Бамперы","Bumpers","バンパー"):tr("Триггеры","Triggers","トリガー");
    case Resolution: std::snprintf(buf,sizeof buf,"%d × %d",jail_render_width(v),544*v);break;
    case Rate: std::snprintf(buf,sizeof buf,"%d FPS",v);break;
    case Aspect: {
        const char *names[]={tr("Авто","Auto","自動"),"Vita","16:9","16:10","21:9","32:9"};
        static_assert(sizeof names / sizeof *names == JAIL_ASPECT_COUNT, "JAIL aspect labels");
        return names[v];
    }
    case Samples: case Filtering: std::snprintf(buf,sizeof buf,"%d×",v);break;
    case Antialias: return v==2?"FXAA HD":v?"FXAA":tr("Выкл.","Off","オフ");
    case Typeface: return v?tr("Системный","System","システム"):tr("Игровой","Game","ゲーム標準");
    case Tracking: std::snprintf(buf,sizeof buf,"%+.1f",v*.1);break;
    case Rumble: case Opacity: case Contrast: case Saturation: case BgmGain: case VoiceGain: case EffectsGain: case Size: case Volume: case Sharpness: case Hud: std::snprintf(buf,sizeof buf,"%d%%",v);break;
    case Fps: if(v==2)return tr("Детально","Detailed","詳細"); break;
    default: break;
    }
    if (*buf) return buf;
    return v?tr("Вкл.","On","オン"):tr("Выкл.","Off","オフ");
}
static const char *hint(int row) {
    switch(row) {
    case GameLanguage: return tr("Язык текста и меню игры изменится после перезапуска.","Restart the game to change the language of text and menus.","再起動後にゲーム内の言語が変わります。");
    case HD: case Classic: return tr("Применить профиль графики.","Apply display settings.","画面設定を適用します。");
    case Leveling: return tr("Сглаживает перепады громкости. Исходный микс доступен при отключении.","Reduces differences between quiet and loud sounds.","小さい音と大きい音の差を抑えます。");
    case Rumble: return tr("Сила отклика при ударе. 0% отключает вибрацию.","Impact strength. Set to 0% to disable rumble.","攻撃時の振動の強さ。0%で無効になります。");
    case PadTarget: case PadApply:
        if(!*jail_pad_name())return tr("Подключите геймпад для настройки профиля.","Connect a controller to edit its profile.","コントローラーを接続してください。");
        if(g_pad_rebind>=0)return tr("Нажмите кнопку на геймпаде. B на клавиатуре отменяет ввод.","Press a pad button. Keyboard B cancels.","ボタンを押してください。キーボードのBでキャンセルします。");
        if(pad_target==PADB_N)return tr("Подтвердите сброс привязок этого геймпада.","Confirm to reset bindings for this controller.","このコントローラーの割り当てをリセットします。");
        return tr("Выберите кнопку, затем «Назначение». Занятые кнопки меняются местами.","Choose a button, then Binding. Occupied buttons swap.","ボタンを選び「割り当て」で変更します。使用中のボタンは交換します。");
    case History: return tr("В диалоге F3 открывает журнал, в журнале повторяет озвучку.","F3 opens history in dialogue and replays a voiced line in history.","会話中にF3で履歴を開き、履歴内でF3を押すと音声を再生します。");
    case Opacity: return tr("0% скрывает фон окна. 100% сохраняет вид из настроек игры.","From transparent to the original dialogue panel.","透明から元の背景まで調整します。");
    case Samples: return tr("Применится при следующем запуске. 4× требует больше видеопамяти.","Applies on next launch. 4× uses more VRAM.","次回起動時に反映します。4×はビデオメモリを多く使用します。");
    case Hud: return tr("0% — в центре, 100% — по краям экрана.","0% centres the HUD. 100% moves it to the edges.","0%で中央寄り、100%で画面端に配置します。");
    case Rate: return tr("Для 120 и 144 FPS нужен экран с высокой частотой.","120 and 144 FPS require a high refresh rate display.","120・144 FPSには高リフレッシュレート対応の画面が必要です。");
    case Confirm: return tr("Вторая кнопка отвечает за отмену. Вступит в силу после паузы.","The other button cancels. Applies on resume.","もう一方のボタンでキャンセルします。ゲーム再開時に反映されます。");
    case Prompts: return tr("Авто следует за последним устройством ввода.","Auto follows the last input device.","最後に使った入力機器に合わせて表示を切り替えます。");
    case Size: return tr("Размер текста в диалогах.","Adjust dialogue text size.","会話の文字サイズを調整します。");
    }
    return tr("Настройки сохраняются автоматически.","Settings are saved automatically.","設定は自動的に保存されます。");
}
#include "jail_manual.h"
static void draw() {
    ImGuiIO &io=ImGui::GetIO();
    float w=io.DisplaySize.x,h=io.DisplaySize.y;
    if(w<=0 || h<=0)return;
    if(manual::open){manual::draw(io);return;}
    const float s=std::fmin(w/960.f,h/544.f);
    Canvas a{ImGui::GetBackgroundDrawList(),s,(h-544*s)/2,(w-960*s)/2};
    auto rect=[&](float x,float y,float x2,float y2,ImU32 c){a.d->AddRectFilled(a.at(x,y),a.at(x2,y2),c);};
    auto over=[&](float x,float y,float x2,float y2){
        if(!ImGui::IsMouseHoveringRect(a.at(x,y),a.at(x2,y2),false))return false;
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);return true;
    };
    bool click=ImGui::IsMouseClicked(0);
    if(ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight,false)||ImGui::IsKeyPressed(ImGuiKey_Backspace,false)
        || (over(841,54,915,99)&&click)){overlay_close();return;}
    if(ImGui::IsKeyPressed(ImGuiKey_Q,false)||ImGui::IsKeyPressed(ImGuiKey_GamepadL1,false))select_page(page-1);
    if(ImGui::IsKeyPressed(ImGuiKey_E,false)||ImGui::IsKeyPressed(ImGuiKey_GamepadR1,false))select_page(page+1);
    for(int i=0;i<page_count;i++)if(over(46,129+i*42,260,171+i*42)&&click)select_page(i);
    Page p=pages[page];
    if(p.icon==Size && std::getenv("JAIL_GAME_LANGUAGES")) ++p.count;
    int move=pressed(ImGuiKey_DownArrow,ImGuiKey_GamepadDpadDown,ImGuiKey_GamepadLStickDown)
            -pressed(ImGuiKey_UpArrow,ImGuiKey_GamepadDpadUp,ImGuiKey_GamepadLStickUp);
    int prev=selected;
    selected=(selected+move+p.count)%p.count;
    auto center=[&](int i){return (p.count==8?151.f:164.f)+i*(p.count==8?36.5f:p.count>5?40.f:51.f);};
    bool accept=pressed(ImGuiKey_Enter,ImGuiKey_GamepadFaceDown,ImGuiKey_Space,false);
    int hover=-1;
    for(int i=0;i<p.count;i++)if(over(284,center(i)-19,888,center(i)+19)){
        hover=i;
        if(io.MouseDelta.x || io.MouseDelta.y || click || io.MouseWheel)selected=i;
    }
    if(g_pad_rebind>=0){selected=p.count-1;hover=-1;}
    int row=p.rows[selected];
    bool action=row==PadApply || row==HD || row==Classic || row==Resume;
    bool repeat=row==Rumble || row==Reading || row==Opacity || row==Contrast || row==Saturation || row==Size || row==Tracking || row==Sharpness || (row>=BgmGain && row<=EffectsGain) || row==Volume || row==Hud;
    int dir=pressed(ImGuiKey_RightArrow,ImGuiKey_GamepadDpadRight,ImGuiKey_GamepadLStickRight,repeat)
           -pressed(ImGuiKey_LeftArrow,ImGuiKey_GamepadDpadLeft,ImGuiKey_GamepadLStickLeft,repeat);
    if(hover>=0) {
        if(click && action)accept=true;
        else if(click)dir=io.MousePos.x<a.at(772,0).x && io.MousePos.x>a.at(650,0).x?-1:1;
        if(io.MouseWheel)dir=io.MouseWheel>0?1:-1;
    }
    if(g_pad_rebind<0 && row!=History && enabled(row) && (accept || (!action && dir))) {
        change(row,dir?dir:1);
        if(row==Resume)return;
        focus=0;
    }
    if(prev!=selected)focus=0;
    focus=std::fmin(1.f,focus+io.DeltaTime*9);
    const int pad=jail_pc_family();
    const ImU32 rule=IM_COL32(226,228,240,32),dim=IM_COL32(136,140,154,255);
    a.d->AddRectFilled({0,0},{w,h},IM_COL32(5,6,10,154));
    rect(46,42,914,502,IM_COL32(14,15,21,249));
    rect(46,42,260,502,IM_COL32(9,10,15,255));
    a.d->AddRectFilledMultiColor(a.at(46,42),a.at(260,220),IM_COL32(107,8,31,163),0,0,0);
    rect(46,42,132,45,red);
    a.iris(95,89);
    a.label(display,23,134,81,"J A I L",white);
    a.label(bold,11,135,102,"TOKYO GHOUL",muted);
    a.label(display,30,290,85,tr(p.ru,p.en,p.jp),white);
    a.label(bold,12,803,84,tr("ПАУЗА","PAUSED","一時停止"),muted,1);
    a.badge(865,84,48,pad?(pad==1?"O":"B"):"ESC",white);
    a.line(288,119,887,119,rule,1);
    for(int i=0;i<page_count;i++){
        float y=150+i*42;
        if(i==page){
            rect(46,y-21,260,y+21,IM_COL32(86,15,32,255));
            rect(46,y-21,50,y+21,red);
        }
        a.icon(pages[i].icon,80,y,i==page?red:muted);
        a.label(bold,17,107,y,tr(pages[i].ru,pages[i].en,pages[i].jp),i==page?white:muted);
    }
    bool book_hover=over(46,386,260,428);
    if(book_hover)rect(46,386,260,428,IM_COL32(56,24,36,255));
    const int device=jail_pc_family();
    a.badge(80,407,30,device?(device==1?"TRI":"Y"):"M",red);
    a.label(bold,16,107,407,tr("Руководство","Manual","説明書"),book_hover?white:muted);
    if((click && book_hover)||ImGui::IsKeyPressed(ImGuiKey_M,false)||
       ImGui::IsKeyPressed(ImGuiKey_GamepadFaceUp,false))manual::show();
    a.badge(89,458,36,pad?(pad==1?"L1":"LB"):"Q",muted);
    a.badge(133,458,36,pad?(pad==1?"R1":"RB"):"E",muted);
    a.label(body,14,164,458,tr("Разделы","Tabs","タブ切替"),muted);
    for(int i=0;i<p.count;i++){
        int id=p.rows[i];
        float y=center(i);
        bool on=i==selected,usable=enabled(id);
        if(on){
            ImU32 edge=IM_COL32(133,8,36,255);
            a.d->AddRectFilledMultiColor(a.at(284,y-18),a.at(883,y+18),edge,red,red,edge);
            a.d->AddTriangleFilled(a.at(883,y-18),a.at(896,y-18),a.at(883,y+18),red);
            rect(284,y-18,287,y+18,white);
        }else a.line(290,y+20,883,y+20,rule,.65f);
        ImU32 c=on?white:usable?white:dim;
        float offset=on?4*focus:0;
        a.icon(id,310+offset,y,on?white:usable?muted:dim);
        a.label(on?bold:body,18,337+offset,y,name(id),c);
        if(id==Rumble || (id>=BgmGain && id<=EffectsGain) || id==Volume || id==Sharpness || id==Hud){
            for(int j=0;j<20;j++)rect(538+j*6,y-5,542+j*6,y+5,read_value(id)>=5*(j+1)?(on?white:red):rule);
        }
        if(usable && id!=PadApply && id!=History && id!=HD && id!=Classic && id!=Resume){
            a.arrow(685,y,-1,on?white:muted);a.arrow(859,y,1,on?white:muted);
        }
        char buf[64]={};
        const char *v=value_text(id,buf);
        if(id==Resume && pad)v=pad==1?"X":"A";
        a.label(bold,16,772,y,v,c,.5f);
    }
    a.line(288,430,887,430,rule,1);
    const char *note=g_save_failed?tr("Ошибка сохранения настроек","Settings could not be saved","設定を保存できませんでした"):hint(row);
    a.label(body,14,290,458,note,g_save_failed?red:muted);
    if((row==PadApply || row==PadTarget) && *jail_pad_name()){
        a.d->PushClipRect(a.at(286,464),a.at(885,495),true);
        a.label(bold,13,290,481,jail_pad_name(),red);
        a.d->PopClipRect();
    }
}
