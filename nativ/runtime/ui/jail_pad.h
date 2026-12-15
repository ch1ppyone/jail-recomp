#pragma once
/* Included by window.c. The SDL thread owns profiles and both motors.
 * Render thread publishes only an impact bitmask. */
static char profile_key[32],profile_name[96];
static unsigned pending_hits;
static int rumble_test,profile_sony;
static void jail_pad_select(SDL_Gamepad *pad) {
    profile_key[0]=profile_name[0]=0;
    profile_sony=0;
    __atomic_store_n(&pending_hits,0,__ATOMIC_RELEASE);
    if(!pad || !jail_display())return;
    SDL_GamepadType kind=SDL_GetGamepadType(pad);
    profile_sony=kind==SDL_GAMEPAD_TYPE_PS3 || kind==SDL_GAMEPAD_TYPE_PS4 || kind==SDL_GAMEPAD_TYPE_PS5;
    SDL_GUID guid=SDL_GetGamepadGUIDForID(SDL_GetGamepadID(pad));
    const char *serial=SDL_GetGamepadSerial(pad);
    uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<sizeof guid.data;i++)hash=(hash^guid.data[i])*1099511628211ull;
    if(serial)while(*serial)hash=(hash^(unsigned char)*serial++)*1099511628211ull;
    snprintf(profile_key,sizeof profile_key,"jail_pad_%016llx",(unsigned long long)hash);
    const char *name=SDL_GetGamepadName(pad);
    snprintf(profile_name,sizeof profile_name,"%s",name?name:"Gamepad");
}
int jail_pad_sony(void){return profile_sony;}
const char *jail_pad_name(void){return profile_name;}
int jail_pad_button(int i){return i>=0 && i<PADB_N?pad_map[i]:-1;}
static void jail_profile_save(void) {
    char value[2*PADB_N+1];
    for(int i=0;i<PADB_N;i++) snprintf(value+i*2,3,"%02x",(unsigned)(pad_map[i]+1));
    settings_set_str(profile_key,value);
    settings_save();
}
static void jail_profile_load(void) {
    if(!*profile_key)return;
    char data[80];
    const char *value=settings_str(profile_key,"",data,sizeof data);
    if(strlen(value)!=PADB_N*2)return;
    int map[PADB_N];
    for(int i=0;i<PADB_N;i++){
        unsigned v;
        if(sscanf(value+i*2,"%2x",&v)!=1 || (v && !pad_bind_button_name((int)v-1)))return;
        map[i]=(int)v-1;
        for(int j=0;j<i;j++)if(v && map[j]==map[i])return;
    }
    memcpy(pad_map,map,sizeof map);
}
void jail_pad_hit(int player) {
    __atomic_fetch_or(&pending_hits,player?2u:1u,__ATOMIC_RELEASE);
}
void jail_pad_test(void) {rumble_test=1;}
static void jail_pad_poll(SDL_Gamepad *pad,int paused){
    unsigned hits=__atomic_exchange_n(&pending_hits,0,__ATOMIC_ACQ_REL);
    int test=rumble_test;
    rumble_test=0;
    if(!pad || (!test && (!hits || paused)))return;
    int level=settings_int("jail_rumble",65);
    level=level>100?100:level<0?0:level;
    int heavy=test || (hits&2);
    if(level || test) SDL_RumbleGamepad(pad,(heavy?610:130)*level,(heavy?370:490)*level,heavy?145:65);
}
