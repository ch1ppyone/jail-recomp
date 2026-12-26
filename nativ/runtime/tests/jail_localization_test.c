/* From runtime: cc -D_GNU_SOURCE -DRECOMP_JAIL_TEXT -Icore -Igfx -I../recompiler
 * tests/jail_localization_test.c core/{io,fios,psarc,jail_audio,settings}.c -lz -lpthread -o /tmp/jail-localization
 * (cd "$(mktemp -d)" && /tmp/jail-localization) */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "hle.h"
#include "settings.h"

static uint8_t mem[4096];
uint8_t *recomp_mem = mem;
uint32_t recomp_watch_lo, recomp_watch_hi;
void recomp_watch_write(uint32_t a, uint32_t v, int width) {}
void gwatch_read_open(uint32_t a, uint32_t n) {}
void gwatch_write_begin(uint32_t a, uint32_t n) {}
void gwatch_write_end(uint32_t a, uint32_t n) {}
uint64_t display_frames(void) { return 0; }

enum { PATH = 32, DATA = 512, HANDLE = 1024, STACK = 2048 };
static int32_t call(const char *name, uint32_t a, uint32_t b, uint32_t d, uint32_t e) {
    Cpu cpu = {0};
    cpu.r[0]=a; cpu.r[1]=b; cpu.r[2]=d; cpu.r[3]=e; cpu.r[13]=STACK;
    for (const HleEntry *fn = !strncmp(name,"sceIo",5) ? hle_io : hle_fios; fn->name; ++fn)
        if (!strcmp(fn->name,name)) { fn->fn(&cpu); return (int32_t)cpu.r[0]; }
    abort();
}

static void put(const char *path, const char *text) {
    FILE *f = fopen(path,"wx");
    assert(f && fputs(text,f) >= 0 && !fclose(f));
}

static void check(const char *path, const char *text) {
    int n = (int)strlen(text);
    strcpy((char *)G(PATH),path);
    assert(!call("sceIoGetstat",PATH,DATA,0,0) && RD64(DATA+8) == (uint64_t)n);
    int fd = call("sceIoOpen",PATH,1,0,0);
    assert(fd > 0 && call("sceIoRead",fd,DATA,100,0) == n && !memcmp(G(DATA),text,n));
    assert(!call("sceIoClose",fd,0,0,0));
    assert(call("sceFiosFileExistsSync",0,PATH,0,0) == 1);
    assert(call("sceFiosFileGetSizeSync",0,PATH,0,0) == n);
    assert(!call("sceFiosStatSync",0,PATH,DATA,0) && RD64(DATA) == (uint64_t)n);
    WR64(STACK,100);
    assert(call("sceFiosFileReadSync",0,PATH,DATA,0) == n && !memcmp(G(DATA),text,n));
}

#define USR "PSP2_GAME/USRDIR/"
#define APP "fs/app0/" USR
#define PACK "lang/" USR
int main(void) {
    const char *dirs[] = {"fs","fs/app0","fs/app0/PSP2_GAME",APP,APP "env",
        "fs/savedata0","fs/savedata0/PSP2_GAME","fs/savedata0/" USR,
        "lang","lang/PSP2_GAME",PACK,PACK "env"};
    for (size_t i=0; i<sizeof dirs/sizeof *dirs; ++i) assert(!mkdir(dirs[i],0700));
    put(APP "first.dat","jp"); put(PACK "first.dat","english");
    put(APP "env/env_other.dat","unchanged");
    put(APP "bgm.awb","audio"); put(PACK "bgm.awb","ignored");
    put(APP "env/other.dat","other"); put(PACK "env/other.dat","ignored");
    put("fs/savedata0/" USR "first.dat","save");
    put(PACK "resource.dat","script"); put(PACK "Font.gf","font");
    put(PACK "env/env_option.dat","options");
    put(APP "env/env_escape.dat","original");
    assert(!symlink("../../../../fs/savedata0/" USR "first.dat",PACK "env/env_escape.dat"));
    char *pack = realpath("lang",NULL);
    assert(pack);
    setenv("RECOMP_FS","fs",1);
    setenv("RECOMP_TITLE","PCSG00615",1);
    unsetenv("JAIL_LOCALIZATION");
    check("app0:" USR "first.dat","jp");
    setenv("JAIL_LOCALIZATION",pack,1);
    free(pack);
    check("app0:/" USR "first.dat","english");
    assert(call("sceIoOpen",PATH,0x402,0,0)<0);
    assert(call("sceIoRemove",PATH,0,0,0)<0);
    WR32(DATA,18);
    assert(call("sceFiosFHOpenSync",0,HANDLE,PATH,DATA)<0);
    assert(call("sceFiosFileDeleteSync",0,PATH,0,0)<0);
    check("app0:" USR "first.dat","english");
    check("/app0/" USR "resource.dat","script");
    check(USR "Font.gf","font");
    check("app0:/psp2_game//usrdir/env/ENV_OPTION.DAT","options");
    check("app0:" USR "env/env_other.dat","unchanged");
    check("app0:" USR "env/env_escape.dat","original");
    check("app0:" USR "env/other.dat","other");
    check("app0:" USR "bgm.awb","audio");
    check("savedata0:" USR "first.dat","save");
    check("app0:" USR "env/../first.dat","jp");
    strcpy((char *)G(PATH),"app0:" USR);
    int dir = call("sceIoDopen",PATH,0,0,0), found = 0;
    assert(dir > 0);
    while (call("sceIoDread",dir,DATA,0,0) == 1)
        if (!strcmp((char *)G(DATA+0x58),"first.dat")) found = RD64(DATA+8) == 7;
    assert(found && !call("sceIoDclose",dir,0,0,0));
    assert(!call("sceFiosDHOpenSync",0,HANDLE,PATH,0));
    found = 0;
    while (!call("sceFiosDHReadSync",0,RD32(HANDLE),DATA,0))
        if (!strcmp((char *)G(DATA+16),"first.dat")) found = RD64(DATA) == 7;
    assert(found && !call("sceFiosDHCloseSync",0,RD32(HANDLE),0,0));
    settings_load("settings.ini");
    settings_load_shared("shared.ini");
    settings_set_int("jail_game_language",4);
    assert(settings_save() && access("shared.ini",F_OK)<0);
    FILE *ini=fopen("settings.ini","r");
    char contents[512]={0};
    assert(ini && fread(contents,1,sizeof contents-1,ini)>0 && strstr(contents,"jail_game_language = 4\n"));
    fclose(ini);
    setenv("RECOMP_TITLE","OTHER",1);
    check("app0:" USR "first.dat","jp");
    return 0;
}
