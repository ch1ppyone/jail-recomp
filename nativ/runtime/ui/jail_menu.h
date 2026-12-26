#include "jail_display.h"
#include "jail_audio.h"
/* Desktop pause screen for PCSG00615. Included only by overlay.cpp, after
 * the platform settings actions. All measurements use a 960 x 544 canvas. */
extern "C" int jail_pc_family(void);
extern "C" void jail_pad_test(void);
extern "C" const char *jail_pad_name(void);
extern "C" int jail_pad_button(int);
extern "C" int jail_pad_sony(void);
extern "C" int jail_render_width(int);
extern "C" void jail_resize(int mode);
namespace jail_menu {
enum Row { Resume, Resolution, Aspect, Hud, Rate, Antialias, Filtering, Sharpness, Typeface, Size, Tracking, Volume, Fullscreen, Fps, HD, Classic, Prompts, Clicks, Shoulders, Mode, Confirm, BgmGain, VoiceGain, EffectsGain, Leveling, Samples, Saturation, Contrast, Opacity, Reading, History, Rumble, PadTarget, PadApply, GameLanguage, Count };
static ImFont *body, *bold, *display;

enum class LanguageId { RU, EN, JP };
static LanguageId menu_language;
static const char *tr(const char *ru, const char *en, const char *jp) {
    return menu_language == LanguageId::JP ? jp : menu_language == LanguageId::RU ? ru : en;
}
static int selected, page, pad_target;
static const char *const game_languages[] = {"RU", "EN", "JP", "PT-BR", "ES", "FR", "DE", "IT", "ZH-CN", "KO"};
constexpr int language_count = sizeof game_languages / sizeof *game_languages;
static float focus;

static ImFont *load(ImGuiIO &io, const char *path, ImFont *fallback) {
	FILE *file = std::fopen(path, "rb");
	if (!file) return fallback;
	std::fclose(file);
	ImFont *face = io.Fonts->AddFontFromFileTTF(path, 19, nullptr, menu_language == LanguageId::JP ? io.Fonts->GetGlyphRangesJapanese() : io.Fonts->GetGlyphRangesCyrillic());
	return face ? face : fallback;
}

static bool japanese_fonts(ImGuiIO &io) {
    // ImGui 1.92 loads glyphs on demand. Prefer Japanese faces for regional kanji.
    static const char *const pairs[][2] = {
#if defined(__APPLE__)
        {"/System/Library/Fonts/ヒラギノ角ゴシック W3.ttc", "/System/Library/Fonts/ヒラギノ角ゴシック W6.ttc"},
#elif defined(_WIN32)
        {"C:/Windows/Fonts/YuGothR.ttc", "C:/Windows/Fonts/YuGothB.ttc"},
        {"C:/Windows/Fonts/meiryo.ttc","C:/Windows/Fonts/meiryob.ttc"},
        {"C:/Windows/Fonts/msgothic.ttc",nullptr},
#else
        {"/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc","/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"},
        {"/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc","/usr/share/fonts/noto-cjk/NotoSansCJK-Bold.ttc"},
        {"/usr/share/fonts/google-noto-cjk/NotoSansCJK-Regular.ttc","/usr/share/fonts/google-noto-cjk/NotoSansCJK-Bold.ttc"},
        {"/usr/share/fonts/opentype/ipafont-gothic/ipag.ttf",nullptr},
#endif
    };
    for (auto &pair : pairs) {
        body = load(io, pair[0], nullptr);
        if (!body || !body->IsGlyphInFont(0x3042) || !body->IsGlyphInFont(0x753b)) continue;
        bold = pair[1] ? load(io, pair[1], body) : body;
        display = bold;
        return true;
    }
    if (!ui::text_drawable("ゲームの画面設定")) return false;
    display = bold = body = io.Fonts->Fonts[0];
    return true;
}

static void init(ImGuiIO &io) {
	const char *id = std::getenv("RECOMP_TITLE");
	active = id && !std::strcmp(id, "PCSG00615") && !std::getenv("RECOMP_STOCK_MENU");
	if (!active) return;

    const char *lang = std::getenv("JAIL_UI_LANG");
    menu_language = LanguageId::EN;
    if (lang && !std::strcmp(lang,"RU")) menu_language = LanguageId::RU;
    if (lang && !std::strcmp(lang,"EN")) menu_language = LanguageId::EN;
    if (lang && !std::strcmp(lang,"JP")) {
        menu_language = LanguageId::JP;
        if (japanese_fonts(io)) return;
        std::fprintf(stderr,"JAIL: no Japanese UI font available, using English.\n");
        menu_language = LanguageId::EN;
    }
#if defined(__APPLE__)
	const char *regular = "/System/Library/Fonts/Supplemental/Arial.ttf";
	const char *heavy = "/System/Library/Fonts/Supplemental/Arial Bold.ttf";
	const char *black = "/System/Library/Fonts/Supplemental/Arial Black.ttf";
#elif defined(_WIN32)
	const char *regular = "C:/Windows/Fonts/segoeui.ttf";
	const char *heavy = "C:/Windows/Fonts/segoeuib.ttf";
	const char *black = "C:/Windows/Fonts/seguibl.ttf";
#else
	const char *regular = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
	const char *heavy = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf";
	const char *black = nullptr;
#endif
	body = load(io, regular, io.Fonts->Fonts[0]);
	bold = load(io, heavy, body);
	display = black ? load(io, black, bold) : bold;
}

static int clamp(int x, int lo, int hi) { return x < lo ? lo : x > hi ? hi : x; }
static bool native_text() { return settings_int("jail_text", 1) != 0; }
static bool enabled(int row) {
    if (row==PadApply || row==PadTarget)return *jail_pad_name()!=0;
    if (row == Filtering) return !std::getenv("RECOMP_ANISO");
    if (row == Antialias) return !std::getenv("RECOMP_POST_AA") && !gfx_gpu_fsr_active();
	if (row == Sharpness) return !std::getenv("RECOMP_SHARPEN");
	return row != Typeface && row != Reading && row != Tracking;
}
static int read_value(int row) {
	char buf[20];
    if (row>=BgmGain && row<=Leveling) return jail_audio_percent(row-BgmGain);
    switch (row) {
    case GameLanguage: {
        const int fallback = std::getenv("JAIL_PROFILE") ? 0 : 2;  // Private profile RU, release JP.
        int lang = settings_int("jail_game_language",fallback);
        return lang >= 0 && lang < language_count ? lang : fallback;
    }
    case Rumble: return clamp(settings_int("jail_rumble",65),0,100);
    case PadTarget: return pad_target;
    case Opacity: return clamp(settings_int("jail_panel",100),0,100);
    case Reading: return clamp(settings_int("jail_cps",0),0,120);
    case Samples: { int n=settings_int("jail_msaa",1); return n==4?4:n==2?2:1; }
    case Saturation: case Contrast: return clamp(settings_int(row==Saturation?"jail_sat":"jail_contrast",100),50,150);
    case Confirm: return settings_int("jail_cross_confirm",1)!=0;
    case Prompts: return clamp(settings_int("jail_prompts",0),0,3);
    case Clicks: return settings_int("jail_clicks",1)!=0;
    case Shoulders: return !strcmp(settings_str("shoulder_buttons","triggers",buf,sizeof buf),"bumpers");
    case Mode:
        settings_str("input_mode","auto",buf,sizeof buf);
        return !strcmp(buf,"pad")?1:!strcmp(buf,"kbm")?2:0;
    case Aspect: return jail_aspect_mode(settings_int("jail_aspect",0));
	case Hud: return clamp(settings_int("jail_hud",100),0,100);
	case Rate: return display_frame_rate();
	case Resolution: return gfx_gpu_render_scale_wanted();
	case Filtering: return clamp(settings_int("anisotropy",16),1,16);
#if defined(__APPLE__)
    case Antialias: return clamp(settings_int("post_aa",2),0,2);
#else
    case Antialias: return settings_int("post_aa",1)!=0;
#endif
	case Sharpness: return clamp((int)std::lround(100*settings_float("sharpen", .35)), 0, 100);
	case Typeface: return native_text();
	case Size: return clamp(settings_int("jail_size", 100), 85, 115);
	case Tracking: return clamp(settings_int("jail_spacing", 0), -5, 10);
	case Volume: return clamp((int)std::lround(100*settings_float("volume", 1)), 0, 100);
	case Fullscreen: return window_get_fullscreen() != 0;
	case Fps: return metrics_osd_level();
	default: return 0;
	}
}

static void change(int row, int dir) {
	int value = read_value(row);
	switch (row) {
	case HD: case Classic: {
        const bool hd=row==HD;
        settings_set_int("jail_aspect",hd?2:1);
        jail_resize(hd?2:1);
        gfx_gpu_render_scale_request(hd?clamp(2,1,gfx_gpu_render_scale_max()):1);
        if(enabled(Antialias)) settings_set_int("post_aa",hd);
        if(enabled(Filtering)) settings_set_int("anisotropy",hd?16:1);
        if(enabled(Sharpness)) settings_set_float("sharpen",hd?.35:0);
        set_frame_rate(hd?60:30);
        return;
    }
    case GameLanguage: settings_set_int("jail_game_language",(value+dir+language_count)%language_count); break;
    case Rumble: settings_set_int("jail_rumble",clamp(value+dir*5,0,100)); jail_pad_test();break;
    case PadTarget: pad_target=(pad_target+dir+PADB_N+1)%(PADB_N+1); return;
    case PadApply:
        if(pad_target==PADB_N)window_pad_reset();
        else g_pad_rebind=pad_target;
        return;
    case Opacity: settings_set_int("jail_panel",clamp(value+dir*5,0,100)); break;
    case Reading: settings_set_int("jail_cps",clamp(value+dir*5,0,120)); break;
    case History: return;
    case Samples: settings_set_int("jail_msaa",dir>0?(value==4?1:value*2):(value==1?4:value/2)); break;
    case Saturation: case Contrast: settings_set_int(row==Saturation?"jail_sat":"jail_contrast",clamp(value+5*dir,50,150)); break;
    case Confirm: settings_set_int("jail_cross_confirm",!value); break;
    case Prompts: settings_set_int("jail_prompts",(value+dir+4)%4); break;
    case Clicks: settings_set_int("jail_clicks",!value); break;
    case Shoulders: settings_set_str("shoulder_buttons",value?"triggers":"bumpers"); break;
    case Mode: {
        const char *names[]={"auto","pad","kbm"};
        settings_set_str("input_mode",names[(value+dir+3)%3]); break;
    }
    case Resume: overlay_close(); return;
    case Hud: settings_set_int("jail_hud",clamp(value+dir*5,0,100)); break;
    case Rate: {
        const int rates[]={30,60,120,144};
        int pos=value>=144?3:value>=120?2:value>=60?1:0;
        set_frame_rate(rates[(pos+4+dir)%4]);return;
    }
    case Filtering:
        settings_set_int("anisotropy",dir>0?(value>=16?1:value*2):(value<=1?16:value/2));
        break;
    case Aspect:
        value = (value + dir + JAIL_ASPECT_COUNT) % JAIL_ASPECT_COUNT;
        settings_set_int("jail_aspect", value);
        jail_resize(value);
        break;
	case Resolution:
		// Defer GPU work until the game resumes. The renderer saves the applied value.
		gfx_gpu_render_scale_request(clamp(value + dir, 1, gfx_gpu_render_scale_max()));
		return;
	case Antialias:
#ifdef __APPLE__
        settings_set_int("post_aa",(value+dir+3)%3);
#else
        settings_set_int("post_aa",!value);
#endif
        break;
	case Sharpness: settings_set_float("sharpen", clamp(value + dir*5, 0, 100)*.01f); break;
	case Typeface: settings_set_int("jail_text", !value); break;
	case Size: settings_set_int("jail_size", clamp(value + dir*5, 85, 115)); break;
	case Tracking: settings_set_int("jail_spacing", clamp(value + dir, -5, 10)); break;
	case BgmGain: case VoiceGain: case EffectsGain:
        jail_audio_adjust(row-BgmGain,clamp(value+dir*5,0,100)); break;
    case Leveling: jail_audio_adjust(JA_LEVEL,!value); break;
    case Volume: set_volume(clamp(value + dir*5, 0, 100)*.01f); return;
	case Fullscreen: window_set_fullscreen(!value); return;
	case Fps: set_osd((value + dir + 3) % 3); return;
	}
	save_settings();
}

constexpr ImU32 white = IM_COL32(251,249,246,255), muted = IM_COL32(175,182,193,255);
constexpr ImU32 red = IM_COL32(245,39,70,255), ink = IM_COL32(10,12,17,255);
struct Canvas {
	ImDrawList *d;
	float scale, top, left;
	ImVec2 at(float x, float y) const { return {left+x*scale, top + y*scale}; }
	void line(float x, float y, float x2, float y2, ImU32 c, float w = 1.4f) const {
		d->AddLine(at(x,y), at(x2,y2), c, w*scale);
	}
	void label(ImFont *font, float size, float x, float y, const char *s, ImU32 color, float align=0) const {
		const float px = std::round(size * scale);
		ImVec2 pos = at(x,y);
		if (align) pos.x -= align*font->CalcTextSizeA(px, FLT_MAX, 0, s).x;
		pos.y -= px*.5f;
		d->AddText(font, px, pos, color, s);
	}
	void arrow(float x, float y, float dir, ImU32 c) const {
		line(x-dir*2, y-4, x+dir*2, y, c);
		line(x+dir*2, y, x-dir*2, y+4, c);
	}
	void badge(float x, float y, float width, const char *s, ImU32 color) const {
		d->AddRect(at(x-width/2,y-9), at(x+width/2,y+9), color, 3*scale, scale*.8f);
		label(bold, 11, x, y, s, color, .5f);
	}

	void icon(int row, float x, float y, ImU32 c) const {
		switch (row) {
		case Resume:
			d->AddTriangleFilled(at(x-5,y-8),at(x+8,y),at(x-5,y+8),c);
			break;
		case HD: case Classic:
        case Resolution:
			d->AddRect(at(x-9,y-7),at(x+9,y+5),c,1.5f*scale,1.4f*scale);
			line(x,y+5,x,y+8,c); line(x-5,y+8,x+5,y+8,c);
			break;
		case Rumble: case PadTarget: case PadApply: case Prompts: case Clicks: case Mode: case Confirm: case Shoulders:
        case Filtering:
            for(int j=0;j<3;j++){
                line(x-8,y+j*5-3,x+1,y+j*5-7,c);
                line(x+1,y+j*5-7,x+8,y+j*5-3,c);
            }
            break;
        case Antialias:
            line(x-8,y+7,x+7,y-8,c,2);
			for (int i=0; i<3; ++i) {
				float u=x-3+i*5, v=y+8-i*5;
				line(u,v,u,v-5,c); line(u,v-5,u+5,v-5,c);
			}
			break;
		case Samples: case Contrast: case Saturation: case Sharpness:
			d->AddCircle(at(x,y),8*scale,c,32,1.5f*scale);
			d->PathArcTo(at(x,y),6*scale,1.571f,4.712f,20);
			d->PathFillConvex(c);
			break;
		case Typeface:
			line(x-7,y-7,x+7,y-7,c,2); line(x,y-7,x,y+7,c,2);
			line(x-3,y+7,x+3,y+7,c); line(x-7,y-7,x-7,y-4,c); line(x+7,y-7,x+7,y-4,c);
			break;
		case GameLanguage: case Opacity: case Reading: case History: case Size:
			label(bold,15,x-5,y+1,"A",c,.5f); label(bold,21,x+6,y-1,"A",c,.5f);
			break;
		case Tracking:
			line(x-9,y-7,x-9,y+7,c); line(x+9,y-7,x+9,y+7,c);
			line(x-5,y,x+5,y,c); arrow(x-4,y,-1,c); arrow(x+4,y,1,c);
			break;
		case BgmGain: case VoiceGain: case EffectsGain: case Leveling: case Volume:
			d->AddRectFilled(at(x-9,y-3),at(x-4,y+3),c);
			d->AddTriangleFilled(at(x-9,y),at(x-1,y-7),at(x-1,y+7),c);
			for (float r : {5.f,9.f}) {
				d->PathArcTo(at(x-1,y),r*scale,-.8f,.8f,12);
				d->PathStroke(c,1.5f*scale);
			}
			break;
		case Hud:
            line(x-8,y-7,x-8,y+7,c); line(x+8,y-7,x+8,y+7,c);
            arrow(x-4,y,-1,c); arrow(x+4,y,1,c);
            break;
        case Aspect:
        case Fullscreen:
			for (float i : {-1.f,1.f}) for (float j : {-1.f,1.f}) {
				line(x+i*8,y+j*7,x+i*3,y+j*7,c,1.7f);
				line(x+i*8,y+j*7,x+i*8,y+j*2,c,1.7f);
			}
			break;
		case Rate:
		case Fps:
			for (int i=0; i<3; ++i) d->AddRectFilled(at(x-8+i*6,y+1-i*4),at(x-4+i*6,y+7),c);
			break;
		}
	}

	void iris(float x, float y) const {
		d->AddCircleFilled(at(x,y),20*scale,IM_COL32(74,7,23,255),64);
		d->AddCircleFilled(at(x,y),17*scale,red,64);
		d->AddCircleFilled(at(x,y),12.5f*scale,ink,64);
		d->AddCircle(at(x,y),8*scale,red,36,1.4f*scale);
		for (int i=0; i<32; ++i) {
			float a=i*.19635f;
			float r=15-(i%3);
			line(x+17*std::cos(a), y+15*std::sin(a), x+r*std::cos(a+.13f), y+r*std::sin(a+.13f), ink,.85f);
		}
		for (float a : {.1f, 3.24f}) {
			d->PathArcTo(at(x,y),23*scale,a,a+1.9f,36);
			d->PathStroke(red,1.3f*scale);
		}
		d->AddTriangleFilled(at(x-34,y+19),at(x+31,y-21),at(x-5,y+1),red);
		d->AddCircleFilled(at(x+6,y-7),2.6f*scale,white,16);
	}

};

static bool pressed(ImGuiKey key, ImGuiKey pad, ImGuiKey stick, bool repeat = true) {
	return ImGui::IsKeyPressed(key,repeat) || ImGui::IsKeyPressed(pad,repeat) || ImGui::IsKeyPressed(stick,repeat);
}

#include "jail_pages.h"
} // namespace jail_menu


extern "C" int jail_pc_selected_card(void);
namespace jail_menu {
/* Screen-space hover only. The game still owns the selected card, combat
 * timing and confirmation. Use the same centred picture as jail_panel. */
static void card_hover(ImGuiIO &io) {
    if(!active)return;
    const int selected_slot=jail_pc_selected_card();
    if(selected_slot<0 || selected_slot>=7)return;
    const float k=window_aspect_widen();
    const float scale=fminf(io.DisplaySize.x/(960*fmaxf(1,k)),io.DisplaySize.y*fminf(1,k)/544);
    if(scale<=0)return;
    const float cx=io.DisplaySize.x*.5f,cy=io.DisplaySize.y*.5f;
    // A short easing motion on selection, independent of the emulated frame rate.
    static double changed, last;
    static int prior=-1;
    double now=ImGui::GetTime();
    if(prior!=selected_slot || now-last>.15){prior=selected_slot;changed=now;}
    last=now;
    float ease=std::exp(-10.f*(float)(now-changed));
    float size=scale*(54+7*ease+1.4f*std::sin((float)now*5));
    float sx=cx+(selected_slot*90-240)*scale, sy=cy+178*scale;
    ImDrawList *draw=ImGui::GetForegroundDrawList();
    for(float side : {-1.f,1.f}){
        float peak=sy+side*size;
        draw->AddTriangleFilled({sx,peak},{sx-5*scale,peak+side*5*scale},
            {sx+5*scale,peak+side*5*scale},IM_COL32(255,244,228,215));
    }
    if(!settings_int("jail_clicks",1) || jail_pc_family()!=0)return;
    const float x=480+(io.MousePos.x-cx)/scale,y=272+(io.MousePos.y-cy)/scale;
    if(!(x>=195 && x<825 && y>=400 && y<501))return;
    int slot=(int)((x-195)/90);
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    ImDrawList *d=ImGui::GetForegroundDrawList();
    float r=scale*(45+2*sinf((float)ImGui::GetTime()*6));
    float a=cx+(slot*90-240)*scale,b=cy+178*scale;
    ImVec2 p[]={{a,b-r},{a+r,b},{a,b+r},{a-r,b}};
    d->AddConvexPolyFilled(p,4,IM_COL32(255,255,255,30));
    for(int i=0;i<4;i++)d->AddLine(p[i],p[(i+1)%4],white,1.8f*scale);
}
}
