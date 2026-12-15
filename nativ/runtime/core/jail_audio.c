#include "jail_audio.h"
#include "settings.h"
#include <string.h>
#include <strings.h>

/* The CRI streams share a pool of NGS voices. Follow the bank's HCA start
 * instead of assigning permanent roles to the first few voice numbers. */
static const char *const audio_keys[]={"jail_bgm","jail_voice","jail_fx","jail_level"};
static int levels[JA_COUNT];
static unsigned char music_fd[4096];
static uint64_t music_until;
extern uint64_t display_frames(void);
void jail_audio_init(void) {
    for(int i=0;i<JA_COUNT;i++){
        int n=settings_int(audio_keys[i],i==JA_LEVEL?0:100);
        if(i==JA_LEVEL)n=n>0;
        __atomic_store_n(&levels[i],n<0?0:n>100?100:n,__ATOMIC_RELEASE);
    }
}
int jail_audio_percent(int i) {return __atomic_load_n(&levels[i],__ATOMIC_ACQUIRE);}
void jail_audio_adjust(int i,int n) {
    settings_set_int(audio_keys[i],n);
    __atomic_store_n(&levels[i],n,__ATOMIC_RELEASE);
}
void jail_audio_file(int fd,const char *path) {
    if((unsigned)fd>=sizeof music_fd)return;
    const char *name=strrchr(path,'/');
    int music=name && (!strcasecmp(name,"/bgm.awb") || !strcasecmp(name,"/music.awb"));
    __atomic_store_n(music_fd+fd,music,__ATOMIC_RELEASE);
}
void jail_audio_read(int fd,const void *data,int64_t bytes) {
    if((unsigned)fd<sizeof music_fd && __atomic_load_n(music_fd+fd,__ATOMIC_ACQUIRE) &&
       bytes>=16 && !memcmp(data,"HCA\0",4))
        __atomic_store_n(&music_until,display_frames()+48,__ATOMIC_RELEASE);
}
int jail_audio_source(int mono) {
    if(mono)return JA_VOICE;
    uint64_t end=__atomic_exchange_n(&music_until,0,__ATOMIC_ACQ_REL);
    return end && display_frames()<=end ? JA_BGM : JA_FX;
}
