#include "jail_audio.h"
#include <assert.h>
#include <string.h>
static uint64_t frame;
uint64_t display_frames(void){return frame;}
int settings_int(const char *k,int d){return !strcmp(k,"jail_bgm")?125:d;}
void settings_set_int(const char *key,int v){assert(!strcmp(key,"jail_voice") && v==65);}
int main(void){
    const char hca[16]="HCA";
    jail_audio_init();
    assert(jail_audio_percent(JA_BGM)==100 && jail_audio_percent(JA_LEVEL)==0);
    jail_audio_adjust(JA_VOICE,65);
    assert(jail_audio_percent(JA_VOICE)==65);
    jail_audio_file(4,"app0:PSP2_GAME/USRDIR/bgm.awb");
    jail_audio_read(4,hca,16);
    frame+=9;
    assert(jail_audio_source(1)==JA_VOICE);
    assert(jail_audio_source(0)==JA_BGM);
    assert(jail_audio_source(0)==JA_FX);
    jail_audio_read(4,hca,16);
    frame+=50;
    assert(jail_audio_source(0)==JA_FX);
    jail_audio_file(4,"app0:PSP2_GAME/USRDIR/se.awb");
    jail_audio_read(4,hca,16);
    assert(jail_audio_source(0)==JA_FX);
}
