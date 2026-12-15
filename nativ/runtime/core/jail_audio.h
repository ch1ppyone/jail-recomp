#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { JA_BGM, JA_VOICE, JA_FX, JA_LEVEL, JA_COUNT };
int jail_audio_source(int mono);
void jail_audio_init(void);
void jail_audio_file(int fd,const char *path);
void jail_audio_read(int fd,const void *data,int64_t bytes);
void jail_audio_adjust(int channel,int percent);
int jail_audio_percent(int channel);
#ifdef __cplusplus
}
#endif
